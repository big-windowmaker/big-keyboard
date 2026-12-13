/* SPDX-License-Identifier: GPL-2.0-or-later
 *
 * Controle na tela: uma sobreposição transparente em tela cheia com os
 * controles (bk-controls.c), ligados ao controle virtual (bk-vpad.c).
 *
 * Só recebe toques sobre os controles: a região de entrada é a união dos
 * círculos, o resto da tela continua sendo do jogo. Wayland: layer-shell
 * na camada OVERLAY (acima de janelas em tela cheia que o compositor deixe
 * cobrir), sem teclado; X11: janela override-redirect com forma de entrada
 * (a transparência pede um compositor, como o picom da sessão). Uma janela
 * DOCK "sempre acima" ficava atrás do jogo em tela cheia: o Window Maker,
 * o KWin e o xfwm4 põem a tela cheia acima das docas (EWMH). Fora do
 * gerenciador, ela volta ao topo quando ele reempilha as janelas
 * (_NET_CLIENT_LIST_STACKING ou _NET_ACTIVE_WINDOW na raiz mudam).
 *
 * Toque remoto: os dedos de um celular no Moonlight chegam pelo
 * touchscreen virtual do Sunshine, lido em bk-remote.c, que entrega aqui os
 * que caem num controle (bk_overlay_remote_claim); cada dedo é um toque
 * independente, como na tela local.
 * O controle fica no monitor transmitido (--output), porque o toque chega
 * normalizado à imagem desse monitor. O dispositivo sumir (fim da sessão,
 * queda da rede detectada pelo Sunshine) solta tudo o que os dedos seguravam.
 *
 * Tela de bloqueio: com a sessão bloqueada (ext-session-lock no Wayland), só
 * o bloqueador aparece; o controle continua aberto e o controle virtual
 * chega ao bloqueador, mas o desenho fica atrás dele. Enquanto está na
 * tela, o layout (como aparece), o monitor e o PID ficam em
 * $XDG_RUNTIME_DIR/big-keyboard/lock-gamepad.ini, que o módulo do gtklock
 * do big-wm desenha por cima do bloqueio, só para ver (os toques continuam
 * vindo para cá). Fechar o controle apaga o arquivo; um PID morto o anula.
 *
 * O botão com o teclado, no alto ao centro, troca o controle pelo teclado
 * ao soltar o dedo (o teclado tem o botão de volta); o controle virtual
 * continua ligado, e o jogo não o vê sair.
 *
 * Editor (--edit-gamepad): arrastar move, a alça do canto redimensiona,
 * guias aparecem quando um centro alinha com outro, e uma barra OPENSTEP
 * no alto adiciona, remove, troca a função, ajusta zona morta,
 * sensibilidade e opacidade, salva e restaura o padrão.
 */
#include "bk-app.h"
#include "bk-controls.h"

#include <errno.h>
#include <glib/gi18n.h>
#include <glib-unix.h>
#include <glib/gstdio.h>
#include <unistd.h>

#include <linux/input-event-codes.h>
#include <math.h>
#include <string.h>
#ifdef BK_HAVE_WAYLAND
#include <gdk/gdkwayland.h>
#include <gtk-layer-shell.h>
#endif
#ifdef BK_HAVE_X11
#include <gdk/gdkx.h>
#include <X11/Xlib.h>
#endif

typedef enum { TB_ADD_BTN, TB_ADD_STICK, TB_ADD_DPAD, TB_DEL, TB_FUNC, TB_DZ, TB_SENS, TB_OPAC, TB_SAVE,
               TB_RESET, TB_DONE, TB_N } ToolButton;
static const char *tb_label[TB_N] = { N_("+ Button"), N_("+ Stick"), N_("+ D-pad"), N_("Remove"), N_("Function"), N_("Dead zone"),
                                      N_("Sensitivity"), N_("Opacity"), N_("Save"), N_("Default"), N_("Done") };

struct BkOverlay {
    BkApp *app;
    GtkWidget *win, *area;
    gboolean layer, edit;
#ifdef BK_HAVE_X11
    Atom stacking, active; /* propriedades da raiz que o gerenciador muda ao reempilhar */
#endif
    BkCtlLayout lay;
    BkCtlState st;
    BkCtlSink sink;
    int w, h;
    /* editor */
    int sel, drag;           /* controle selecionado / arrastado */
    gboolean resizing;
    double grab_dx, grab_dy;
    int guide_x, guide_y;    /* controle com quem alinha (-1 nenhum) */
    double tb_dy, tb_grab;   /* a barra do editor, arrastada pelo título */
    gboolean tb_moving;
    const void *edit_owner;  /* quem usa o editor: um dedo, o mouse ou um dedo remoto */
    char status[160];
    GdkMonitor *monitor;     /* onde está (NULL: o compositor escolhe) */
    /* botão do teclado: o toque que o apertou, e a troca já pedida */
    gboolean sw_armed;
    const void *sw_seq;
    guint sw_idle;
    /* animação de toque */
    gint64 pressed_at[BKC_MAX];
    gboolean was_held[BKC_MAX];
    guint anim_tick;
};

static void
s_button(void *d, int code, bool down)
{
    bk_vpad_button(((BkOverlay *)d)->app->vpad, code, down);
}
static void
s_stick(void *d, int side, double x, double y)
{
    bk_vpad_stick(((BkOverlay *)d)->app->vpad, side, x, y);
}
static void
s_trigger(void *d, int side, double v)
{
    bk_vpad_trigger(((BkOverlay *)d)->app->vpad, side, v);
}
static void
s_hat(void *d, int x, int y)
{
    bk_vpad_hat(((BkOverlay *)d)->app->vpad, x, y);
}
static void
s_sync(void *d)
{
    bk_vpad_sync(((BkOverlay *)d)->app->vpad);
}

/* ---- região de entrada --------------------------------------------------- */

static void
update_input_region(BkOverlay *ov)
{
    GdkWindow *gw = gtk_widget_get_window(ov->win);
    if (!gw)
        return;
    cairo_region_t *reg = cairo_region_create();
    if (ov->edit) {
        cairo_rectangle_int_t all = { 0, 0, ov->w, ov->h };
        cairo_region_union_rectangle(reg, &all); /* editando: a tela toda */
    } else {
        for (int i = 0; i < ov->lay.n; i++) {
            const BkCtl *c = &ov->lay.c[i];
            if (!c->enabled)
                continue;
            double d = bk_ctl_px(&ov->lay, c, ov->h) * 1.15;
            cairo_rectangle_int_t r = { (int)(c->x * ov->w - d / 2), (int)(c->y * ov->h - d / 2), (int)d, (int)d };
            cairo_region_union_rectangle(reg, &r);
        }
        double cx, cy, rr;
        bk_ctl_switch_button(ov->w, ov->h, &cx, &cy, &rr);
        rr *= 1.15;
        cairo_rectangle_int_t sw = { (int)(cx - rr), (int)(cy - rr), (int)(2 * rr) + 1, (int)(2 * rr) + 1 };
        cairo_region_union_rectangle(reg, &sw);
    }
    gdk_window_input_shape_combine_region(gw, reg, 0, 0);
    cairo_region_destroy(reg);
}

/* ---- desenho ------------------------------------------------------------- */

static void
tb_rect(BkOverlay *ov, int i, double *x, double *y, double *w, double *h)
{
    /* cabe na tela: botões mais estreitos em telas pequenas; arrastada pelo
     * título, a barra sai de cima dos controles que cobria */
    double bw = MIN(104, (ov->w - 24.0) / TB_N - 4), bh = 26, total = TB_N * (bw + 4) - 4;
    *x = (ov->w - total) / 2 + i * (bw + 4);
    *y = MAX(30, MIN(30 + ov->tb_dy, ov->h - bh - 30));
    *w = bw;
    *h = bh;
}

static void
label(cairo_t *cr, const char *t, double cx, double cy, double fs, double r, double g, double b)
{
    PangoLayout *l = pango_cairo_create_layout(cr);
    PangoFontDescription *fd = pango_font_description_from_string("Helvetica, Nimbus Sans, DejaVu Sans, Sans Bold");
    pango_font_description_set_absolute_size(fd, fs * PANGO_SCALE);
    pango_layout_set_font_description(l, fd);
    pango_layout_set_text(l, t, -1);
    int w, h;
    pango_layout_get_pixel_size(l, &w, &h);
    cairo_set_source_rgb(cr, r, g, b);
    cairo_move_to(cr, round(cx - w / 2.0), round(cy - h / 2.0));
    pango_cairo_show_layout(cr, l);
    pango_font_description_free(fd);
    g_object_unref(l);
}

/* Animação de toque: quando cada controle foi apertado (µs). */
static gboolean
on_anim_tick(GtkWidget *w, GdkFrameClock *fc, gpointer data)
{
    (void)fc;
    BkOverlay *ov = data;
    gint64 now = g_get_monotonic_time();
    gboolean more = FALSE;
    for (int i = 0; i < ov->lay.n; i++)
        more |= bk_ctl_paint_animating(&ov->lay, now, ov->pressed_at[i]);
    gtk_widget_queue_draw(w);
    if (!more)
        ov->anim_tick = 0;
    return more ? G_SOURCE_CONTINUE : G_SOURCE_REMOVE;
}

/* Marca os controles que acabaram de ser apertados e anima, se preciso. */
static void
note_presses(BkOverlay *ov)
{
    gint64 now = g_get_monotonic_time();
    gboolean anim = FALSE;
    for (int i = 0; i < ov->lay.n && i < BKC_MAX; i++) {
        gboolean h = bk_ctl_touch_of(&ov->st, i) >= 0;
        if (h && !ov->was_held[i])
            ov->pressed_at[i] = now;
        ov->was_held[i] = h;
        anim |= bk_ctl_paint_animating(&ov->lay, now, ov->pressed_at[i]);
    }
    if (anim && !ov->anim_tick)
        ov->anim_tick = gtk_widget_add_tick_callback(ov->area, on_anim_tick, ov, NULL);
}

static void
draw_selection(BkOverlay *ov, cairo_t *cr, int i)
{
    const BkCtl *c = &ov->lay.c[i];
    double d = bk_ctl_px(&ov->lay, c, ov->h), r = d / 2, cx = c->x * ov->w, cy = c->y * ov->h;
    cairo_new_path(cr);
    cairo_set_source_rgb(cr, 0.1, 0.45, 0.95);
    cairo_set_line_width(cr, 3);
    cairo_rectangle(cr, cx - r - 4, cy - r - 4, d + 8, d + 8);
    cairo_stroke(cr);
    cairo_rectangle(cr, cx + r - 6, cy + r - 6, 14, 14); /* alça de tamanho */
    cairo_fill(cr);
}

static gboolean
on_draw(GtkWidget *w, cairo_t *cr, gpointer data)
{
    (void)w;
    BkOverlay *ov = data;
    cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
    cairo_set_source_rgba(cr, 0, 0, 0, ov->edit ? 0.35 : 0);
    cairo_paint(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
    if (ov->edit) {
        /* guias de alinhamento */
        cairo_set_source_rgba(cr, 0.95, 0.85, 0.2, 0.9);
        cairo_set_line_width(cr, 1);
        if (ov->guide_x >= 0 && ov->sel >= 0) {
            double x = round(ov->lay.c[ov->sel].x * ov->w) + 0.5;
            cairo_move_to(cr, x, 0);
            cairo_line_to(cr, x, ov->h);
            cairo_stroke(cr);
        }
        if (ov->guide_y >= 0 && ov->sel >= 0) {
            double y = round(ov->lay.c[ov->sel].y * ov->h) + 0.5;
            cairo_move_to(cr, 0, y);
            cairo_line_to(cr, ov->w, y);
            cairo_stroke(cr);
        }
    }
    note_presses(ov);
    gint64 now = g_get_monotonic_time();
    for (int i = 0; i < ov->lay.n; i++)
        if (ov->edit || ov->lay.c[i].enabled) /* jogando, um desligado não aparece */
            bk_ctl_paint(cr, &ov->lay, &ov->st, ov->w, ov->h, i, now, ov->pressed_at[i]);
    if (ov->edit && ov->sel >= 0)
        draw_selection(ov, cr, ov->sel);
    if (!ov->edit)
        bk_ctl_paint_switch(cr, &ov->lay, ov->w, ov->h, ov->sw_armed, bk_draw_icon_keyboard);
    if (ov->edit) {
        double x, y, bw, bh;
        tb_rect(ov, 0, &x, &y, &bw, &bh);
        double total = TB_N * (bw + 4) - 4;
        bk_draw_titlebar(cr, x - 6, y - 26, total + 12, 22, _("On-screen gamepad editor"), 12);
        cairo_set_source_rgb(cr, 0.667, 0.667, 0.667);
        cairo_rectangle(cr, x - 6, y - 4, total + 12, bh + 30);
        cairo_fill(cr);
        bk_draw_bevel(cr, x - 6, y - 4, total + 12, bh + 30, TRUE, FALSE);
        for (int i = 0; i < TB_N; i++) {
            tb_rect(ov, i, &x, &y, &bw, &bh);
            cairo_set_source_rgb(cr, 0.75, 0.75, 0.75);
            cairo_rectangle(cr, x, y, bw, bh);
            cairo_fill(cr);
            bk_draw_bevel(cr, x, y, bw, bh, TRUE, FALSE);
            label(cr, _(tb_label[i]), x + bw / 2, y + bh / 2, bw < 90 ? 9.5 : 11, 0, 0, 0);
        }
        label(cr, ov->status, ov->w / 2.0, y + bh + 12, 11, 0, 0, 0);
    }
    return TRUE;
}

/* ---- editor ---------------------------------------------------------------- */

static void
set_status(BkOverlay *ov, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    g_vsnprintf(ov->status, sizeof ov->status, fmt, ap);
    va_end(ap);
}

static void
describe(BkOverlay *ov)
{
    if (ov->sel < 0) {
        set_status(ov, _("Tap a control to select it; drag to move, the blue handle changes the size. Opacity "
                         "%.0f%%."),
                   ov->lay.opacity * 100);
        return;
    }
    const BkCtl *c = &ov->lay.c[ov->sel];
    set_status(ov, _("%s — size %.0f%%, dead zone %.0f%%, sensitivity %.1f×, opacity %.0f%%"), bk_ctl_label(c),
               c->size * 100, c->deadzone * 100, c->sens, ov->lay.opacity * 100);
}

static void
editor_button(BkOverlay *ov, int b)
{
    static const int funcs[] = { BTN_SOUTH, BTN_EAST, BTN_WEST, BTN_NORTH, BTN_TL, BTN_TR, BTN_SELECT, BTN_START,
                                 BTN_THUMBL, BTN_THUMBR, BTN_MODE };
    BkCtl *c = ov->sel >= 0 ? &ov->lay.c[ov->sel] : NULL;
    switch (b) {
    case TB_ADD_BTN:
    case TB_ADD_STICK:
    case TB_ADD_DPAD:
        if (ov->lay.n >= BKC_MAX) {
            set_status(ov, _("Limit of %d controls."), BKC_MAX);
            return;
        }
        ov->lay.c[ov->lay.n] = (BkCtl){ b == TB_ADD_BTN ? BKC_BUTTON : b == TB_ADD_STICK ? BKC_STICK : BKC_DPAD,
                                        b == TB_ADD_BTN ? BTN_SOUTH : 0, 0.5, 0.5, b == TB_ADD_BTN ? 0.11 : 0.26,
                                        b == TB_ADD_BTN ? 0 : 0.15, 1.0, true };
        ov->sel = ov->lay.n++;
        break;
    case TB_DEL:
        if (!c)
            return;
        memmove(&ov->lay.c[ov->sel], &ov->lay.c[ov->sel + 1], (size_t)(ov->lay.n - ov->sel - 1) * sizeof(BkCtl));
        ov->lay.n--;
        ov->sel = -1;
        break;
    case TB_FUNC:
        if (!c)
            return;
        if (c->kind == BKC_BUTTON) {
            int k = 0;
            for (size_t i = 0; i < G_N_ELEMENTS(funcs); i++)
                if (funcs[i] == c->code)
                    k = (int)i;
            c->code = funcs[(k + 1) % G_N_ELEMENTS(funcs)];
        } else if (c->kind == BKC_STICK || c->kind == BKC_TRIGGER) {
            c->code = !c->code; /* esquerdo ↔ direito */
        }
        break;
    case TB_DZ:
        if (c && c->kind != BKC_BUTTON && c->kind != BKC_TRIGGER)
            c->deadzone = c->deadzone >= 0.5 ? 0.05 : c->deadzone + 0.05;
        break;
    case TB_SENS:
        if (c && c->kind == BKC_STICK)
            c->sens = c->sens >= 2.0 ? 0.6 : c->sens + 0.2;
        break;
    case TB_OPAC:
        ov->lay.opacity = ov->lay.opacity >= 0.95 ? 0.2 : ov->lay.opacity + 0.15;
        break;
    case TB_SAVE: {
        int fixed = 0;
        for (int i = 0; i < ov->lay.n; i++)
            fixed += bk_ctl_clamp(&ov->lay.c[i], ov->w, ov->h, ov->lay.scale);
        char *path = bk_ctl_path(ov->lay.name);
        GError *err = NULL;
        if (!bk_ctl_save(&ov->lay, path, &err))
            set_status(ov, _("Could not save: %s"), err->message);
        else if (fixed)
            set_status(ov,
                       ngettext("Saved; %d off-screen control was brought back inside.",
                                "Saved; %d off-screen controls were brought back inside.", fixed),
                       fixed);
        else
            set_status(ov, _("Saved to %s."), path);
        g_clear_error(&err);
        g_free(path);
        gtk_widget_queue_draw(ov->area);
        return;
    }
    case TB_RESET: {
        char name[64];
        g_strlcpy(name, ov->lay.name, sizeof name);
        bk_ctl_default(&ov->lay);
        g_strlcpy(ov->lay.name, name, sizeof ov->lay.name);
        ov->sel = -1;
        break;
    }
    case TB_DONE:
        bk_overlay_set_visible(ov, TRUE, FALSE);
        return;
    }
    describe(ov);
    gtk_widget_queue_draw(ov->area);
}

static void
edit_press(BkOverlay *ov, double x, double y)
{
    double tx, ty, tw, th;
    ov->tb_moving = FALSE;
    tb_rect(ov, 0, &tx, &ty, &tw, &th);
    /* o painel inteiro (título, botões, vãos e status) é da barra: um toque
     * nele não chega ao controle que ela cobre */
    if (x >= tx - 6 && x < tx - 6 + TB_N * (tw + 4) + 8 && y >= ty - 26 && y < ty + th + 26) {
        if (y < ty - 4) {
            ov->tb_moving = TRUE;
            ov->tb_grab = y - ty;
            return;
        }
        for (int i = 0; i < TB_N; i++) {
            double bx, by, bw, bh;
            tb_rect(ov, i, &bx, &by, &bw, &bh);
            if (x >= bx && x < bx + bw && y >= by && y < by + bh) {
                editor_button(ov, i);
                return;
            }
        }
        return;
    }
    if (ov->sel >= 0) { /* a alça do selecionado */
        const BkCtl *c = &ov->lay.c[ov->sel];
        double r = bk_ctl_px(&ov->lay, c, ov->h) / 2, hx = c->x * ov->w + r, hy = c->y * ov->h + r;
        if (fabs(x - hx) < 14 && fabs(y - hy) < 14) {
            ov->resizing = TRUE;
            ov->drag = ov->sel;
            return;
        }
    }
    int i = bk_ctl_hit_edit(&ov->lay, ov->w, ov->h, x, y);
    ov->sel = i;
    ov->drag = i;
    if (i >= 0 && !ov->lay.c[i].enabled) {
        ov->lay.c[i].enabled = true; /* tocado no editor: liga, para arrastar ao lugar */
        update_input_region(ov);
    }
    if (i >= 0) {
        ov->grab_dx = x - ov->lay.c[i].x * ov->w;
        ov->grab_dy = y - ov->lay.c[i].y * ov->h;
    }
    describe(ov);
    gtk_widget_queue_draw(ov->area);
}

static void
edit_move(BkOverlay *ov, double x, double y)
{
    if (ov->tb_moving) {
        ov->tb_dy = y - ov->tb_grab - 30;
        gtk_widget_queue_draw(ov->area);
        return;
    }
    if (ov->drag < 0)
        return;
    BkCtl *c = &ov->lay.c[ov->drag];
    if (ov->resizing) {
        double r = hypot(x - c->x * ov->w, y - c->y * ov->h) / sqrt(2);
        c->size = CLAMP(2 * r / (ov->h * ov->lay.scale), 0.04, 0.6);
    } else {
        c->x = (x - ov->grab_dx) / ov->w;
        c->y = (y - ov->grab_dy) / ov->h;
        /* encaixe: alinha com o centro de outro controle a menos de 8 px */
        ov->guide_x = ov->guide_y = -1;
        for (int i = 0; i < ov->lay.n; i++) {
            if (i == ov->drag)
                continue;
            if (fabs((ov->lay.c[i].x - c->x) * ov->w) < 8) {
                c->x = ov->lay.c[i].x;
                ov->guide_x = i;
            }
            if (fabs((ov->lay.c[i].y - c->y) * ov->h) < 8) {
                c->y = ov->lay.c[i].y;
                ov->guide_y = i;
            }
        }
    }
    describe(ov);
    gtk_widget_queue_draw(ov->area);
}

static void
edit_release(BkOverlay *ov)
{
    if (ov->drag >= 0 && bk_ctl_clamp(&ov->lay.c[ov->drag], ov->w, ov->h, ov->lay.scale))
        set_status(ov, _("The control was going off the screen and was moved back inside."));
    ov->drag = -1;
    ov->tb_moving = FALSE;
    ov->resizing = FALSE;
    ov->guide_x = ov->guide_y = -1;
    gtk_widget_queue_draw(ov->area);
}

/* ---- botão do teclado ------------------------------------------------------ */

static gboolean
on_switch_idle(gpointer data)
{
    BkOverlay *ov = data;
    ov->sw_idle = 0;
    if (gtk_widget_get_visible(ov->win) && !ov->edit)
        bk_app_switch(ov->app, FALSE);
    return G_SOURCE_REMOVE;
}

/* Um toque (local, mouse ou do celular) no botão do teclado: TRUE se é dele.
 * A troca fica para o laço principal: o toque do celular chega de dentro da
 * leitura do touchscreen, que a troca fecha. */
static gboolean
switch_touch(BkOverlay *ov, const void *seq, BkCtlPhase ph, double x, double y)
{
    if (ov->edit)
        return FALSE;
    if (ph == BKC_BEGIN) {
        if (ov->sw_armed || !bk_ctl_switch_hit(ov->w, ov->h, x, y))
            return FALSE;
        ov->sw_armed = TRUE;
        ov->sw_seq = seq;
        gtk_widget_queue_draw(ov->area);
        return TRUE;
    }
    if (!ov->sw_armed || seq != ov->sw_seq)
        return FALSE;
    if (ph == BKC_MOVE)
        return TRUE;
    ov->sw_armed = FALSE;
    ov->sw_seq = NULL;
    gtk_widget_queue_draw(ov->area);
    if (ph == BKC_END && bk_ctl_switch_hit(ov->w, ov->h, x, y) && !ov->sw_idle)
        ov->sw_idle = g_idle_add(on_switch_idle, ov);
    return TRUE;
}

/* ---- entrada -------------------------------------------------------------- */

/* O editor segue quem começou (um dedo, o mouse ou um dedo do celular) até
 * soltar; outro ao mesmo tempo não move nada. */
static void
edit_input(BkOverlay *ov, const void *id, BkCtlPhase ph, double x, double y)
{
    if (ph == BKC_BEGIN && !ov->edit_owner) {
        ov->edit_owner = id;
        edit_press(ov, x, y);
    } else if (id == ov->edit_owner && ph == BKC_MOVE) {
        edit_move(ov, x, y);
    } else if (id == ov->edit_owner && ph != BKC_BEGIN) {
        ov->edit_owner = NULL;
        edit_release(ov);
    }
}

static gboolean
on_touch(GtkWidget *w, GdkEventTouch *ev, gpointer data)
{
    (void)w;
    BkOverlay *ov = data;
    BkCtlPhase ph = ev->type == GDK_TOUCH_BEGIN    ? BKC_BEGIN
                    : ev->type == GDK_TOUCH_UPDATE ? BKC_MOVE
                    : ev->type == GDK_TOUCH_END    ? BKC_END
                                                   : BKC_CANCEL;
    /* Lendo o touchscreen remoto sem exclusividade, o compositor também o
     * entrega aqui: o mesmo dedo não pode valer duas vezes. O dedo que já
     * usava o editor ainda solta. */
    if (bk_remote_shadows_local(ov->app->remote)) {
        if (ov->edit && ev->sequence == ov->edit_owner && ph != BKC_BEGIN && ph != BKC_MOVE)
            edit_input(ov, ev->sequence, ph, ev->x, ev->y);
        return TRUE;
    }
    if (ov->edit) {
        edit_input(ov, ev->sequence, ph, ev->x, ev->y);
        return TRUE;
    }
    if (switch_touch(ov, ev->sequence, ph, ev->x, ev->y))
        return TRUE;
    bk_ctl_touch(&ov->st, &ov->lay, ov->w, ov->h, ev->sequence, ph, ev->x, ev->y, &ov->sink);
    gtk_widget_queue_draw(ov->area);
    return TRUE;
}

/* O mouse vale como um dedo (telas sem toque, testes): uma identidade só
 * para o toque do mouse, a mesma no clique, no movimento e ao soltar. */
static const int mouse_seq = 1;

static gboolean
on_button(GtkWidget *w, GdkEventButton *ev, gpointer data)
{
    (void)w;
    BkOverlay *ov = data;
    if (g_getenv("BIG_KEYBOARD_DEBUG_INPUT"))
        g_printerr("overlay button %d type %d at %.0f,%.0f\n", ev->button, ev->type, ev->x, ev->y);
    if (ev->button != 1 || (ev->type != GDK_BUTTON_PRESS && ev->type != GDK_BUTTON_RELEASE))
        return FALSE;
    BkCtlPhase ph = ev->type == GDK_BUTTON_PRESS ? BKC_BEGIN : BKC_END;
    if (ov->edit) {
        edit_input(ov, &mouse_seq, ph, ev->x, ev->y);
        return TRUE;
    }
    if (switch_touch(ov, &mouse_seq, ph, ev->x, ev->y))
        return TRUE;
    bk_ctl_touch(&ov->st, &ov->lay, ov->w, ov->h, &mouse_seq, ph, ev->x, ev->y, &ov->sink);
    gtk_widget_queue_draw(ov->area);
    return TRUE;
}

static gboolean
on_motion(GtkWidget *w, GdkEventMotion *ev, gpointer data)
{
    (void)w;
    BkOverlay *ov = data;
    if (g_getenv("BIG_KEYBOARD_DEBUG_INPUT"))
        g_printerr("overlay motion state %x at %.0f,%.0f\n", ev->state, ev->x, ev->y);
    if (!(ev->state & GDK_BUTTON1_MASK))
        return FALSE;
    if (ov->edit)
        edit_input(ov, &mouse_seq, BKC_MOVE, ev->x, ev->y);
    else if (!switch_touch(ov, &mouse_seq, BKC_MOVE, ev->x, ev->y))
        bk_ctl_touch(&ov->st, &ov->lay, ov->w, ov->h, &mouse_seq, BKC_MOVE, ev->x, ev->y, &ov->sink);
    gtk_widget_queue_draw(ov->area);
    return TRUE;
}

static void
on_size(GtkWidget *w, GdkRectangle *a, gpointer data)
{
    (void)w;
    BkOverlay *ov = data;
    ov->w = a->width;
    ov->h = a->height;
    update_input_region(ov);
}

/* ---- toque remoto (os dedos chegam por bk-remote.c) ------------------------- */

gboolean
bk_overlay_remote_claim(BkOverlay *ov, double nx, double ny, gboolean under_keyboard)
{
    if (!bk_overlay_visible(ov))
        return FALSE;
    if (ov->edit) /* o editor fica com o dedo; só o de quem começou move (edit_input) */
        return TRUE;
    double x = nx * ov->w, y = ny * ov->h;
    if (bk_ctl_switch_hit(ov->w, ov->h, x, y))
        return TRUE;
    return !under_keyboard && bk_ctl_hit(&ov->lay, ov->w, ov->h, x, y) >= 0;
}

/* Um dedo do celular: o mesmo caminho de um toque na tela local. */
void
bk_overlay_remote_touch(BkOverlay *ov, const void *id, BkCtlPhase ph, double nx, double ny)
{
    if (!bk_overlay_visible(ov))
        return; /* fechou com o dedo na tela: o que ele segurava já foi solto */
    double x = nx * ov->w, y = ny * ov->h;
    if (ov->edit) {
        edit_input(ov, id, ph, x, y);
        return;
    }
    if (switch_touch(ov, id, ph, x, y))
        return;
    bk_ctl_touch(&ov->st, &ov->lay, ov->w, ov->h, id, ph, x, y, &ov->sink);
    gtk_widget_queue_draw(ov->area);
}

/* O monitor configurado (o transmitido), ou NULL para o compositor escolher. */
static GdkMonitor *
target_monitor(BkOverlay *ov)
{
    const char *name = ov->app->cfg.overlay_output;
    GdkMonitor *m = bk_monitor_by_name(gdk_display_get_default(), name);
    if (!m && name[0])
        g_message("monitor %s não encontrado: o controle vai para o principal", name);
    return m;
}

void
bk_overlay_output_changed(BkOverlay *ov)
{
    if (gtk_widget_get_visible(ov->win))
        bk_overlay_set_visible(ov, TRUE, ov->edit);
}

/* ---- público -------------------------------------------------------------- */

static void
load_layout(BkOverlay *ov)
{
    char *path = bk_ctl_path(ov->app->cfg.overlay_layout);
    if (!bk_ctl_load(&ov->lay, path, NULL)) {
        bk_ctl_default(&ov->lay);
        g_strlcpy(ov->lay.name, ov->app->cfg.overlay_layout, sizeof ov->lay.name);
        ov->lay.opacity = ov->app->cfg.overlay_opacity;
    }
    ov->lay.scale = ov->app->cfg.overlay_scale;
    g_free(path);
}

/* ---- espelho para a tela de bloqueio --------------------------------------- */

static char *
mirror_path(void)
{
    return g_build_filename(g_get_user_runtime_dir(), "big-keyboard", "lock-gamepad.ini", NULL);
}

static void
mirror_clear(void)
{
    char *path = mirror_path();
    g_unlink(path);
    g_free(path);
}

static void
on_app_shutdown(GApplication *a, gpointer data)
{
    (void)a;
    (void)data;
    mirror_clear();
}

/* O layout como está na tela, o monitor (geometria lógica, a mesma que o
 * GTK do bloqueador vê) e quem o publica. Gravação atômica. */
static void
mirror_publish(BkOverlay *ov)
{
    if (ov->edit)
        return;
    char *path = mirror_path(), *tmp = g_strconcat(path, ".tmp", NULL);
    GError *err = NULL;
    if (bk_ctl_save(&ov->lay, tmp, &err)) {
        GKeyFile *k = g_key_file_new();
        if (g_key_file_load_from_file(k, tmp, G_KEY_FILE_NONE, NULL)) {
            g_key_file_set_integer(k, "Mirror", "Pid", (int)getpid());
            if (ov->monitor) {
                GdkRectangle g;
                gdk_monitor_get_geometry(ov->monitor, &g);
                gint geo[4] = { g.x, g.y, g.width, g.height };
                g_key_file_set_integer_list(k, "Mirror", "Monitor", geo, 4);
            }
            if (!g_key_file_save_to_file(k, path, &err)) {
                g_message("controle na tela de bloqueio: %s", err->message);
                g_clear_error(&err);
            }
        }
        g_key_file_free(k);
        g_unlink(tmp);
    } else {
        g_message("controle na tela de bloqueio: %s", err->message);
        g_clear_error(&err);
    }
    g_free(tmp);
    g_free(path);
}

#ifdef BK_HAVE_X11
/* O gerenciador reempilhou (uma janela subiu, foi ativada, entrou em tela
 * cheia): o controle volta ao topo. Levantar uma janela override-redirect
 * não muda essas propriedades, então não há laço. */
static GdkFilterReturn
on_root_event(GdkXEvent *xev, GdkEvent *ev, gpointer data)
{
    (void)ev;
    BkOverlay *ov = data;
    XEvent *e = xev;
    if (e->type == PropertyNotify && (e->xproperty.atom == ov->stacking || e->xproperty.atom == ov->active) &&
        gtk_widget_get_visible(ov->win))
        gdk_window_raise(gtk_widget_get_window(ov->win));
    return GDK_FILTER_CONTINUE;
}
#endif

BkOverlay *
bk_overlay_new(BkApp *app)
{
    BkOverlay *ov = g_new0(BkOverlay, 1);
    ov->app = app;
    ov->sel = ov->drag = ov->guide_x = ov->guide_y = -1;
    ov->sink = (BkCtlSink){ s_button, s_stick, s_trigger, s_hat, s_sync, ov };
    bk_ctl_state_init(&ov->st);
    gboolean x11 = FALSE;
#ifdef BK_HAVE_X11
    x11 = GDK_IS_X11_DISPLAY(gdk_display_get_default());
#endif
    /* X11: override-redirect (GTK_WINDOW_POPUP), fora das camadas do
     * gerenciador, para ficar acima de um jogo em tela cheia */
    ov->win = gtk_window_new(x11 ? GTK_WINDOW_POPUP : GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(ov->win), _("Big WM Virtual Keyboard — on-screen gamepad"));
    gtk_application_add_window(app->gtk, GTK_WINDOW(ov->win));
    GdkScreen *scr = gtk_widget_get_screen(ov->win);
    GdkVisual *rgba = gdk_screen_get_rgba_visual(scr);
    if (rgba)
        gtk_widget_set_visual(ov->win, rgba);
    gtk_widget_set_app_paintable(ov->win, TRUE);
#ifdef BK_HAVE_WAYLAND
    if (GDK_IS_WAYLAND_DISPLAY(gdk_display_get_default()) && gtk_layer_is_supported()) {
        ov->layer = TRUE;
        GtkWindow *w = GTK_WINDOW(ov->win);
        gtk_layer_init_for_window(w);
        gtk_layer_set_namespace(w, "big-keyboard-gamepad");
        gtk_layer_set_layer(w, GTK_LAYER_SHELL_LAYER_OVERLAY);
        for (int e = 0; e < GTK_LAYER_SHELL_EDGE_ENTRY_NUMBER; e++)
            gtk_layer_set_anchor(w, e, TRUE);
        gtk_layer_set_exclusive_zone(w, -1);
        gtk_layer_set_keyboard_mode(w, GTK_LAYER_SHELL_KEYBOARD_MODE_NONE);
    }
#endif
    if (!ov->layer) {
        gtk_window_set_type_hint(GTK_WINDOW(ov->win), GDK_WINDOW_TYPE_HINT_DOCK);
        gtk_window_set_decorated(GTK_WINDOW(ov->win), FALSE);
        gtk_window_set_accept_focus(GTK_WINDOW(ov->win), FALSE);
        gtk_window_set_keep_above(GTK_WINDOW(ov->win), TRUE);
        gtk_window_set_skip_taskbar_hint(GTK_WINDOW(ov->win), TRUE);
        gtk_window_stick(GTK_WINDOW(ov->win));
    }
#ifdef BK_HAVE_X11
    if (x11) {
        GdkDisplay *dpy = gdk_display_get_default();
        ov->stacking = gdk_x11_get_xatom_by_name_for_display(dpy, "_NET_CLIENT_LIST_STACKING");
        ov->active = gdk_x11_get_xatom_by_name_for_display(dpy, "_NET_ACTIVE_WINDOW");
        GdkWindow *root = gdk_get_default_root_window();
        gdk_window_set_events(root, gdk_window_get_events(root) | GDK_PROPERTY_CHANGE_MASK);
        gdk_window_add_filter(root, on_root_event, ov);
    }
#endif
    ov->area = gtk_drawing_area_new();
    gtk_widget_add_events(ov->area,
                          GDK_TOUCH_MASK | GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK | GDK_BUTTON1_MOTION_MASK);
    g_signal_connect(ov->area, "draw", G_CALLBACK(on_draw), ov);
    g_signal_connect(ov->area, "touch-event", G_CALLBACK(on_touch), ov);
    g_signal_connect(ov->area, "button-press-event", G_CALLBACK(on_button), ov);
    g_signal_connect(ov->area, "button-release-event", G_CALLBACK(on_button), ov);
    g_signal_connect(ov->area, "motion-notify-event", G_CALLBACK(on_motion), ov);
    g_signal_connect(ov->area, "size-allocate", G_CALLBACK(on_size), ov);
    gtk_container_add(GTK_CONTAINER(ov->win), ov->area);
    load_layout(ov);
    mirror_clear(); /* sobra de uma execução que caiu */
    g_signal_connect(app->gtk, "shutdown", G_CALLBACK(on_app_shutdown), NULL);
    return ov;
}

static void
overlay_hide(BkOverlay *ov, gboolean keep_pad)
{
    if (ov->sw_idle) {
        g_source_remove(ov->sw_idle);
        ov->sw_idle = 0;
    }
    if (ov->anim_tick) {
        gtk_widget_remove_tick_callback(ov->area, ov->anim_tick);
        ov->anim_tick = 0;
    }
    bk_overlay_release(ov); /* botões soltos e analógicos no centro */
    gtk_widget_hide(ov->win);
    mirror_clear();
    if (ov->app->vpad && !keep_pad) { /* o jogo vê o controle sair: nada fica preso nem órfão */
        bk_vpad_free(ov->app->vpad);
        ov->app->vpad = NULL;
    }
}

void
bk_overlay_set_visible(BkOverlay *ov, gboolean visible, gboolean edit)
{
    if (visible) {
        if (!ov->app->vpad && !edit) {
            GError *err = NULL;
            ov->app->vpad = bk_vpad_new(ov->app->cfg.identity, &err);
            if (!ov->app->vpad) {
                g_warning("%s", err->message);
                g_clear_error(&err);
            }
        }
        if (!gtk_widget_get_visible(ov->win))
            load_layout(ov);
        if (edit != ov->edit)
            bk_ctl_release(&ov->st, &ov->lay, &ov->sink); /* jogar ↔ editar: nada fica apertado */
        ov->edit = edit;
        ov->sel = -1;
        ov->drag = -1; /* fechado no meio de um arrasto, nada continua preso */
        ov->tb_moving = ov->resizing = FALSE;
        ov->edit_owner = NULL;
        describe(ov);
        GdkMonitor *target = target_monitor(ov);
#ifdef BK_HAVE_WAYLAND
        if (ov->layer && target != ov->monitor) {
            /* trocar de monitor: o layer-shell só aceita antes de mapear */
            if (gtk_widget_get_visible(ov->win))
                gtk_widget_hide(ov->win);
            gtk_layer_set_monitor(GTK_WINDOW(ov->win), target);
        }
#endif
        ov->monitor = target;
        if (!ov->layer) {
            GdkMonitor *m = target ? target : gdk_display_get_primary_monitor(gdk_display_get_default());
            if (!m)
                m = gdk_display_get_monitor(gdk_display_get_default(), 0);
            GdkRectangle g;
            gdk_monitor_get_geometry(m, &g);
            gtk_window_move(GTK_WINDOW(ov->win), g.x, g.y);
            gtk_window_resize(GTK_WINDOW(ov->win), g.width, g.height);
        }
        gtk_widget_show_all(ov->win);
        update_input_region(ov);
        gtk_widget_queue_draw(ov->area);
        if (edit)
            mirror_clear();
        else
            mirror_publish(ov);
    } else {
        overlay_hide(ov, FALSE);
    }
    bk_app_update_state(ov->app);
}

void
bk_overlay_hide_keep_pad(BkOverlay *ov)
{
    overlay_hide(ov, TRUE);
    bk_app_update_state(ov->app);
}

GdkMonitor *
bk_overlay_monitor(BkOverlay *ov)
{
    return ov ? ov->monitor : NULL;
}

gboolean
bk_overlay_visible(BkOverlay *ov)
{
    return ov && gtk_widget_get_visible(ov->win);
}

void
bk_overlay_release(BkOverlay *ov)
{
    if (!ov)
        return;
    bk_ctl_release(&ov->st, &ov->lay, &ov->sink);
    ov->sw_armed = FALSE;
    ov->sw_seq = NULL;
    if (ov->edit_owner) { /* o fim do dedo de quem arrastava não chega mais */
        ov->edit_owner = NULL;
        edit_release(ov);
    }
    if (ov->area)
        gtk_widget_queue_draw(ov->area);
}

void
bk_overlay_reload(BkOverlay *ov)
{
    if (!bk_overlay_visible(ov) || ov->edit)
        return; /* fechado, relê ao abrir; no editor, o que está na tela é o que vale */
    bk_ctl_release(&ov->st, &ov->lay, &ov->sink);
    load_layout(ov);
    memset(ov->was_held, 0, sizeof ov->was_held);
    mirror_publish(ov);
    update_input_region(ov);
    gtk_widget_queue_draw(ov->area);
}
