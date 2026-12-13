<p align="center">
  <img src="data/icons/big-keyboard.svg" width="96" alt="Ícone do Big WM Virtual Keyboard">
</p>

<h1 align="center">Big WM Virtual Keyboard</h1>

<p align="center">
  <b>Teclado na tela, digitação pelo controle, controle na tela de toque e o celular como controle e mouse.</b><br>
  No visual NeXTSTEP/OPENSTEP do Window Maker, para X11 (Window Maker) e Wayland (wlmaker).
  Parte do <a href="https://github.com/big-windowmaker">Big WindowMaker</a>.
</p>

<p align="center">
  <a href="https://github.com/big-windowmaker/big-keyboard/actions/workflows/ci.yml"><img src="https://github.com/big-windowmaker/big-keyboard/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
  <img src="https://img.shields.io/badge/vers%C3%A3o-0.3.1-informational" alt="Versão 0.3.1">
  <img src="https://img.shields.io/badge/licen%C3%A7a-GPL--2.0--or--later-blue" alt="Licença GPL-2.0-or-later">
  <img src="https://img.shields.io/badge/sess%C3%B5es-X11%20%7C%20Wayland-555" alt="X11 e Wayland">
</p>

<p align="center">
  <img src="docs/screenshots/teclado-x11.png" width="100%" alt="Big WindowMaker no X11 com o teclado flutuante na moldura do Window Maker, sobre o gedit, que recebeu a palavra olá digitada com a tecla morta do acento agudo; à direita das teclas, os botões Controle e Configurar; no Dock, o dockapp do teclado com o LED verde aceso">
</p>
<p align="center"><sub>O teclado flutuante no X11 digitou "olá" (com a tecla morta ´) no gedit, que manteve o foco.
No Dock, à direita, o dockapp com o LED verde do teclado aceso.</sub></p>

## 📑 Sumário

- [O que é](#-o-que-é)
- [Capturas](#-capturas)
- [X11 e Wayland](#-x11-e-wayland)
- [Instalar](#-instalar)
- [Compilar](#-compilar)
- [Usar](#-usar)
- [Ajuda e problemas](#-ajuda-e-problemas)
- [Contribuir](#-contribuir) · [Créditos](#-créditos) · [Licença](#-licença) · [In English](#-in-english)

## ✨ O que é

O **Big WM Virtual Keyboard** (pacote `big-keyboard`) junta num programa só o que uma pessoa precisa para
usar o Big WindowMaker sem teclado físico: na tela de toque, no sofá com um controle de videogame ou
jogando pelo celular.

| Parte | O que faz |
|---|---|
| **Teclado na tela** | ABNT2, US e US internacional, painel **Fn** e painel **☺** (símbolos e emojis). Janela flutuante com a moldura do Window Maker (mover e redimensionar) ou encaixada embaixo, como no celular. Pode abrir sozinho ao tocar num campo de texto e nunca rouba o foco do aplicativo. |
| **Digitação pelo controle** | Xbox, DualShock/DualSense, Steam Deck e genéricos USB/Bluetooth: cursor de tecla em tecla e modo apontar dos analógicos, como no teclado do SteamOS. |
| **Controle na tela** | Botões e analógicos semitransparentes sobre o jogo, também em tela cheia, com multitoque e editor visual. Cinco estilos (clássico, moderno, retrô, neon, minimalista), botões de Xbox, PlayStation ou Nintendo e sete modelos prontos. Os jogos veem um gamepad comum (uinput). |
| **Toque remoto** | Os dedos do celular (Moonlight + Sunshine) apertam o controle na tela e as teclas e, fora deles, viram mouse (touchpad, clique esquerdo e direito, rolagem). Usado pelo Big Remote Play. |
| **Dockapp** | Dois botões num ladrilho do Dock, cada um com um LED: Enter ↵ para o teclado, direcional para o controle na tela. |
| **Xbox Cloud Gaming** | Configura e orienta o uso do [Better xCloud](https://better-xcloud.github.io/) no navegador. |
| **Tela de bloqueio** | O teclado com controle já vem no bloqueador do big-wm (gtklock no Wayland, xsecurelock no X11); a senha nunca passa por este programa. No Wayland, o controle na tela aberto aparece por cima do bloqueio (só o desenho, pelo módulo do gtklock; `OnScreenGamepad=false` no `lock.conf` desliga). |

Ele fica residente desde o login (`big-keyboard --daemon`, autostart só no Window Maker e no wlmaker),
parado em descritores, sem gastar CPU. Abrir o teclado leva cerca de 33 ms
([medições](docs/qa-2026-11-14.md#desempenho-x11-xvfb)).

## 📸 Capturas

| | |
|---|---|
| ![Teclado flutuante no tema escuro, layout ABNT2, com a coluna de botões Controle e Configurar](docs/screenshots/teclado-escuro.png) | ![Painel Fn no tema escuro: Esc, F1 a F12, Ins, Home, PgUp, PrtSc, Del, End, PgDn, setas, Pause, brilho, volume e reproduzir](docs/screenshots/teclado-fn.png) |
| Tema escuro, letras (ABNT2) | Painel **Fn**: funções, navegação, mídia e brilho |
| ![Painel de símbolos e emojis no tema escuro: moedas, sinais, aspas, frações e duas fileiras de emojis](docs/screenshots/teclado-emoji.png) | ![Teclado escuro com os cursores do controle: o branco do direcional e o azul do analógico esquerdo](docs/screenshots/teclado-escuro-controle.png) |
| Painel **☺**: símbolos e emojis | Com um controle físico: cursor branco do direcional e azul do analógico esquerdo |
| ![Big WindowMaker no Wayland: o teclado flutuante, de moldura desenhada no estilo Window Maker, sobre o Kate, onde ele acabou de digitar "olá"](docs/screenshots/teclado-wayland.png) | ![Teclado encaixado embaixo, na largura inteira da tela, logo acima do Dock com Abas, com os botões Ocultar, Controle e Configurar](docs/screenshots/teclado-encaixado.png) |
| Wayland (wlmaker): o teclado flutuante é uma superfície layer-shell com a moldura desenhada por ele | Encaixado (wlmaker): largura inteira, acima do Dock com Abas, com **Ocultar** |

<p align="center">
  <img src="docs/screenshots/controle-na-tela.png" width="100%" alt="Controle na tela semitransparente sobre o papel de parede do Big WindowMaker: gatilhos LT e RT, LB e RB, analógicos L e R, L3 e R3, direcional, A B X Y, Select, Start, o botão do teclado e o botão Guia ao centro">
  <br><sub>O controle na tela no X11, com o compositor picom: o papel de parede aparece através dos botões.
  No alto, ao centro, o botão do teclado, Select, Start e o botão Guia.</sub>
</p>

<p align="center">
  <img src="docs/screenshots/bloqueio-wayland.png" width="80%" alt="Tela de bloqueio do Big WindowMaker no Wayland com o campo de senha e, embaixo, o teclado na tela escuro do próprio bloqueador">
  <br><sub>Na tela de bloqueio (Wayland), o teclado é do próprio bloqueador e usa o mesmo leitor de controle.</sub>
</p>

## 💻 X11 e Wayland

O programa é o mesmo; muda como ele entrega as teclas e como as janelas ficam por cima.

| | X11 (Window Maker) | Wayland (wlmaker) |
|---|---|---|
| Entrega das teclas | XTest, com a tecla do layout da sessão; um caractere fora dele usa um keycode livre remapeado | `zwp_virtual_keyboard_v1` com um keymap XKB gerado sob demanda: qualquer caractere Unicode, independente do layout da sessão |
| Teclado flutuante | a moldura do próprio Window Maker; a janela não aceita foco (`WM_HINTS` input=False) | layer-shell (`keyboard-interactivity none`) com a moldura desenhada no estilo Window Maker: uma janela comum ganharia o foco ao ser tocada |
| Teclado encaixado | tipo DOCK, sem foco | layer-shell ancorado embaixo, nas duas laterais |
| Por cima de tela cheia | janela override-redirect com a moldura desenhada, de volta ao topo quando o gerenciador reempilha | camada OVERLAY do layer-shell |
| Arrastar o teclado | normal | pelo wlmaker do Big WindowMaker (a superfície mantém o ponteiro enquanto o botão está apertado, também fora dela) |
| Reservar espaço | `_NET_WM_STRUT_PARTIAL` | zona exclusiva do layer-shell |
| Controle na tela | janela override-redirect de tela inteira, acima da tela cheia, com entrada só nos botões; transparência só com compositor (picom), sem ele o fundo fica preto | camada OVERLAY do layer-shell (acima da tela cheia no wlmaker do Big WindowMaker) |
| Cliques com o controle na tela aberto | normais: os toques fora dos botões vão para a janela de baixo | normais |
| Mouse pelo toque do celular | XTest | `zwlr_virtual_pointer_v1`, preso ao monitor transmitido |
| Dockapp | no Dock ou no Clip | pelo XWayland, no Dock do wlmaker |

Compositores Wayland sem `zwp_virtual_keyboard_v1` (o GNOME, por exemplo) não recebem as teclas.

## 📥 Instalar

**No Big WindowMaker ele já vem instalado** pela ISO.

Em outro Manjaro ou BigLinux, ative o repositório assinado `[big-wm]` (o passo a passo completo está no
[README do repositório](https://github.com/big-windowmaker/repo#ativar)):

```sh
curl -fsSLO https://raw.githubusercontent.com/big-windowmaker/repo/main/keys/big-wm.asc
gpg --show-keys big-wm.asc      # 2F36 D64F 633B BA80 052F  4893 4AF5 FC29 61C2 E4AF
sudo pacman-key --add big-wm.asc
sudo pacman-key --lsign-key 2F36D64F633BBA80052F48934AF5FC2961C2E4AF
```

Em `/etc/pacman.conf`, **antes** do primeiro repositório (`[core]`, ou `[biglinux-priority]` no
BigLinux):

```ini
[big-wm]
SigLevel = Required
Server = https://github.com/big-windowmaker/repo/releases/download/$arch
```

Depois:

```sh
sudo pacman -Syu big-wm-keyring
sudo pacman -S big-keyboard
```

| Tipo | Pacotes |
|---|---|
| Depende de | `glibc`, `glib2`, `gtk3`, `at-spi2-core`, `cairo`, `pango`, `libx11`, `libxtst`, `libxkbcommon`, `wayland`, `gtk-layer-shell`, `systemd-libs` (libudev), `hicolor-icon-theme`, `librsvg` (o ícone é só SVG), `noto-fonts-emoji` (os emojis do painel ☺) |
| Opcionais | `steam-devices` ou `game-devices-udev` (`/dev/uinput`), `big-wm-lockscreen` (o teclado com controle na tela de bloqueio), `big-wm-session` (menu Dockapps e `big-wm-lock-settings`), `xorg-xwayland` (o dockapp no wlmaker), `picom` (transparência no X11), `sunshine` 2026.1113 ou mais novo (toque remoto do celular) |

Remover: `sudo pacman -R big-keyboard` (as preferências ficam em `~/.config/big-keyboard/` e os layouts do
controle em `~/.local/share/big-keyboard/gamepad-layouts/`).

### Permissões: o /dev/uinput

O programa roda como o usuário e **nunca como root**. Só o **controle virtual** (controle na tela e jogos)
precisa gravar no `/dev/uinput`, que fica com o usuário do assento ativo pela tag `uaccess` de um destes
pacotes:

| Pacote | Repositório |
|---|---|
| `steam-devices` | multilib |
| `game-devices-udev` | extra |

```sh
sudo pacman -S game-devices-udev   # ou steam-devices; depois, saia e entre de novo
test -w /dev/uinput && echo "uinput ok"
```

Sem esse acesso, o teclado, a digitação pelo controle e o dockapp funcionam normalmente. Só o direcional do
dockapp fica esmaecido, e **Configurações > Jogos** mostra o estado do `/dev/uinput`.

A única regra udev do pacote, `70-big-keyboard-remote-touch.rules`, dá ao usuário do assento a leitura de
um dispositivo só: o touchscreen virtual que o Sunshine cria (`libvirtualhid Touchscreen`, em
`/devices/virtual`). Telas de toque físicas e os outros dispositivos de entrada não mudam.

## 🔧 Compilar

Para compilar: `meson`, `gcc`, `pkgconf`, `wayland-protocols`, `gettext` e as bibliotecas de
[Instalar](#-instalar). Os testes não precisam de X11 nem Wayland.

```sh
git clone https://github.com/big-windowmaker/big-keyboard.git
cd big-keyboard
meson setup build --prefix=/usr
meson compile -C build               # build/big-keyboard e build/big-keyboard-dockapp
meson test -C build --print-errorlogs
sudo meson install -C build          # ou, sem instalar: meson install -C build --destdir "$PWD/destino"
```

Com o prefixo padrão (`/usr/local`), o início automático iria para `/usr/local/etc/xdg/autostart`, que a
sessão não lê, e o serviço que o dockapp chama não subiria.

Opções do meson: `-Dx11=` (XTest e o dockapp) e `-Dwayland=` (virtual-keyboard e layer-shell), ambas
`auto`. A regra udev vai para o `udevdir` do `udev.pc` (`/usr/lib/udev/rules.d` no Arch), mesmo com outro
prefixo; sem o `udev.pc`, para `<prefixo>/lib/udev/rules.d`.

O `meson test` roda 8 conjuntos:

| Conjunto | O que testa |
|---|---|
| `keys` | layouts, modificadores, teclas mortas e painéis |
| `geom` | geometria e toque |
| `config` | configuração, inclusive a janela do teclado (modo, por cima, lugar e tamanho) |
| `controls` | o controle na tela: toques, analógico flutuante, aparência gravada, rótulos e cores de cada família, os sete modelos (dentro da tela, sem sobreposição) |
| `touchmouse` | o mouse pelo toque: touchpad, toque direto, clique direito com dois dedos, rolagem, arrasto |
| `vpad` | o gamepad uinput; é pulado sem `/dev/uinput`, como num chroot de build |
| `dock` | o dockapp: áreas de clique, clique e duplo clique, desenho por pixels |
| `rtouch` | o toque remoto (touchscreen do Sunshine) |

**Pacote do Arch/Manjaro** ([`pkgbuild/PKGBUILD`](pkgbuild/PKGBUILD)). Sem `BIG_KEYBOARD_SOURCE`, ele
compila a tag da versão (`v0.3.1`). Para empacotar o que está no seu clone, aponte para o commit:

```sh
cd pkgbuild
BIG_KEYBOARD_SOURCE="git+file://$PWD/..#commit=$(git -C .. rev-parse HEAD)" makepkg -sif
```

O makepkg clona o repositório local, então o pacote leva só o que já foi **commitado**. O `#commit=` fixa o
commit atual mesmo com um espelho antigo em cache, e o `-f` refaz o pacote, que mantém a mesma versão. Se
antes você compilou com a fonte padrão, apague o espelho `pkgbuild/big-keyboard/` (e `pkgbuild/src/`);
senão o makepkg para com "não é um clone de". O CI compila, testa, empacota e roda o `namcap` a cada push.

## 🚀 Usar

| Ação | Como |
|---|---|
| Abrir e fechar o teclado | Enter ↵ do dockapp, `big-keyboard`, **Select + Start** no controle, **Teclado virtual (Big WM)** no menu Aplicativos, ou tocar num campo de texto (se ligado) |
| Abrir e fechar o controle na tela | direcional do dockapp, ou `big-keyboard --gamepad` (`--edit-gamepad` para editar) |
| Configurações | duplo clique no dockapp, botão **Configurar** do teclado, ou `big-keyboard --settings` |
| Trocar o teclado pelo controle na tela | botão **Controle**, à direita das teclas |
| Trocar o controle na tela pelo teclado | botão redondo com o teclado, no alto ao centro do controle |
| Mover e redimensionar o teclado | arraste o título; a barra de baixo (ou a borda da moldura) muda o tamanho |
| Soltar tudo (emergência) | menu do dockapp, **Configurações > Jogos**, ou `big-keyboard --release` |
| Controle no monitor transmitido | `big-keyboard --output=DP-1` (vazio = principal) |
| Toque do celular pelo Moonlight | **Configurações > Celular**, ou `big-keyboard --remote-touch=exclusive` (padrão), `mouse`, `shared` ou `off` |
| Estilo e modelo do controle na tela | **Configurações > Controle na tela** (prévia ao vivo) |

### O dockapp de dois botões

`big-keyboard-dockapp` é um ladrilho de 64×64 px para o Dock ou o Clip do Window Maker (no wlmaker, pelo
XWayland). No menu do Big WindowMaker: **Configurações > Dockapps > Ferramentas > Teclado e controle na
tela**. O dockapp tem 58×58 e deixa livre uma borda fina em volta: segure ali para arrastar o ladrilho. São
dois botões, separados por um sulco que, como a moldura, não aciona nada. Embaixo de cada um, um
LED: verde com a janela aberta, cinza fechada.

<p align="center">
  <img src="docs/screenshots/dockapp.png" width="90%" alt="Cinco estados do dockapp, ampliados três vezes: tudo fechado, teclado aberto, controle na tela aberto, os dois abertos e sem acesso ao /dev/uinput">
  <br><sub>Ampliado 3×, da esquerda para a direita: tudo fechado (LEDs cinza); teclado aberto (Enter
  afundado, LED verde); controle na tela aberto; os dois abertos; sem acesso ao <code>/dev/uinput</code>
  (direcional esmaecido).</sub>
</p>

| Gesto | Na tecla **Enter ↵** | No **direcional** |
|---|---|---|
| Clique | abre ou oculta o teclado | abre ou oculta o controle na tela |
| Duplo clique | abre as configurações, sem alternar nada | o mesmo |
| Segurar além do intervalo de duplo clique | alterna ao soltar | o mesmo |
| Botão direito | menu | menu |
| Parar o ponteiro | dica da metade | dica da metade |

O clique só vale depois do intervalo de duplo clique (`DoubleClickTime` do Window Maker; 250 ms sem a
chave). Apertar a outra metade dispara na hora o clique pendente, então Enter seguido do direcional abre os
dois. Soltar fora do botão ou arrastar o ladrilho não alterna nada. O centro do direcional acende com um
controle físico ligado. O desenho segue o estado do aplicativo: fechar o teclado por fora também solta o
botão.

<table>
  <tr>
    <td width="50%" align="center"><img src="docs/screenshots/dockapp-menu.png" width="288" alt="Menu do botão direito do dockapp: Fechar o teclado, Abrir o controle na tela, Modo híbrido, Escolher o layout do controle, Editar os controles, Configurações, Soltar tudo, Ajuda, Sobre e Sair"><br><sub>Menu: o teclado, o controle na tela ou os dois
        (híbrido), escolher e editar o layout do controle, configurações, soltar tudo, ajuda, sobre, sair.</sub></td>
    <td width="50%" align="center"><img src="docs/screenshots/dockapp-dica.png" width="326" alt="Dica do direcional: Controle na tela, clique para abrir ou ocultar"><br><sub>Dica do direcional,
        com a metade em destaque.</sub></td>
  </tr>
</table>

Sem acesso de escrita ao `/dev/uinput`, o direcional fica esmaecido, a dica explica o motivo e o clique só
fecha um controle já aberto (veja [Permissões](#permissões-o-devuinput)).

### Teclado na tela

- **Layouts**: ABNT2, US e US internacional (`auto` segue o `LANG`); troca pelo botão do layout ou pelo
  Select do controle.
- **Painéis**: letras, **Fn** (F1 a F12, Esc, Home/End, PgUp/PgDn, Ins, Del, PrtSc, setas, mídia e brilho) e
  **☺** (símbolos e emojis).
- **Modificadores**: Shift, Ctrl, Alt, AltGr e Super valem para a próxima tecla com um toque, travam com
  dois (LED verde) e soltam no terceiro. O Caps é persistente.
- **Teclas mortas**: ´ ` ~ ^ ¨.
- **Entrada**: mouse, toque (vários dedos), controle ou teclado físico.
- **Coluna à direita das teclas**: botões grandes, um embaixo do outro: **Controle** (troca pelo controle
  na tela), **Configurar** e, no modo encaixado, **Ocultar**.
- **Janela flutuante** (padrão): a moldura do Window Maker, com título, fechar e barra de redimensionar. Vai
  para qualquer lugar e muda de tamanho; as teclas acompanham, com a proporção mantida. O lugar e o tamanho
  ficam gravados.
- **Janela encaixada**: embaixo, na largura inteira do monitor, como no celular; pode reservar o espaço (as
  janelas sobem).
- **Abrir ao tocar num campo de texto**: o teclado aparece quando um campo onde se digita ganha o foco, e
  pode fechar quando o foco sai dele (só se abriu sozinho). Usa a acessibilidade (AT-SPI), que GTK, Qt,
  Firefox, Chromium e LibreOffice expõem.
- **Ficar por cima**: como as outras janelas, por cima das janelas (padrão) ou por cima de tudo, até de
  jogos, vídeos e apresentações em tela cheia.
- **Foco**: o teclado nunca pega o foco do aplicativo. Tema claro, escuro ou o do Big WindowMaker.

### Controle na tela

Ao abrir o controle na tela, o programa cria um gamepad virtual pelo uinput, que o SDL, o Steam/Proton, o
Wine e os navegadores enxergam como um controle comum. A identidade é genérica (**Big WM Virtual
Gamepad**) ou, só para os jogos que exigem um controle conhecido, **compatível com Xbox 360**
(**Configurações > Jogos**). O gamepad some quando o controle fecha, então nada fica preso. Cada dedo é
independente (multitoque).

O controle fica acima de jogos, vídeos e apresentações em tela cheia: no Wayland pela camada OVERLAY do
layer-shell, no X11 como janela fora das camadas do gerenciador, que volta ao topo quando ele reempilha as
janelas.

<p align="center">
  <img src="docs/screenshots/editor.png" width="100%" alt="Editor do controle na tela: a barra de ferramentas, arrastada pelo título até o meio da tela, deixa à vista o LT, selecionado por um quadro azul com a alça de tamanho">
  <br><sub>Editor (<code>big-keyboard --edit-gamepad</code>): adicionar botão, analógico ou direcional,
  remover, função, zona morta, sensibilidade, opacidade, salvar, padrão. Arraste para mover; a alça azul
  muda o tamanho. Arrastada pelo título, a barra sobe ou desce para mostrar o que estava embaixo dela.</sub>
</p>

Os layouts do controle podem ser duplicados, importados e exportados em **Configurações > Controle na
tela**, e ficam em `~/.local/share/big-keyboard/gamepad-layouts/`.

**Estilos e modelos.** A aparência é de cada layout e vai junto no arquivo dele: um layout "PlayStation" já
abre com ✕ ○ □ △.

<p align="center">
  <img src="docs/screenshots/controle-estilos.png" width="100%" alt="Oito controles na tela: padrão clássico, Xbox moderno, PlayStation, Nintendo Switch, retrô 16 bits, arcade neon, corrida com analógico flutuante e mínimo">
  <br><sub>Os sete modelos e o padrão, com o analógico esquerdo (ou o direcional) apertado: o pino segue o
  dedo e o direcional acende o lado apertado. Capturas sem compositor, por isso o fundo preto.</sub>
</p>

| Opção | Escolhas |
|---|---|
| Estilo | **Clássico** (relevo cinza OPENSTEP), **Moderno** (vidro escuro), **Retrô** (16 bits: cores fortes, contorno grosso e sombra), **Neon** (contorno luminoso), **Minimalista** (só o contorno) |
| Botões | **Xbox** (A B X Y, LB RB, LT RT), **PlayStation** (✕ ○ □ △, L1 R1, L2 R2), **Nintendo** (B A Y X, L R, ZL ZR, − + e Home), com as cores de cada um. Só os nomes e as cores mudam: o botão de baixo continua sendo o botão de baixo para o jogo |
| Cor de destaque | azul, vermelho, verde, roxo, laranja ou cinza (toques e contornos) |
| Analógico | **fixo**, ou **flutuante**: o centro vai aonde o dedo encosta |
| Direcional | **cruz**, **quatro setas** ou **disco** |
| Animação ao tocar | nenhuma, afundar, brilho, onda (um anel que se abre) ou encolher |

| Modelo | Como é |
|---|---|
| Xbox | analógico esquerdo em cima, direcional embaixo; moderno, A B X Y coloridos |
| PlayStation | direcional em cima, analógicos lado a lado embaixo; quatro setas, onda |
| Nintendo Switch | como o Pro Controller: B A Y X, L R ZL ZR, − + e Home; direcional em disco |
| Retrô 16 bits | direcional grande, quatro botões, L e R, sem analógicos |
| Arcade | alavanca e seis botões em duas fileiras, neon |
| Corrida | volante no analógico flutuante, acelerador e freio grandes |
| Mínimo | um analógico flutuante e dois botões, só o contorno |

Criar a partir de um modelo faz um layout novo (nunca sobrescreve um que já exista); depois dá para ajustar
no editor. Layouts sem aparência gravada ficam com o visual clássico. Todos os modelos têm o botão Guia (o
do logo: Xbox, PS ou Home) no alto ao centro.

### Jogar pelo celular: teclas, controle e mouse

Com um Moonlight que envia toques nativos (o oficial para Android ainda não envia; veja o Big Remote Play,
*Compartilhar > Preferências > Controles por toque*) e um Sunshine com o libvirtualhid (2026.1113 ou mais
novo), o Sunshine cria o touchscreen virtual `libvirtualhid Touchscreen`. Enquanto o teclado ou o controle
na tela estiver aberto, este programa o lê direto do kernel (sem depender do compositor; o wlmaker não
entrega toques), e cada dedo vai para o que estiver embaixo dele, vários ao mesmo tempo:

| Embaixo do dedo | O que acontece |
|---|---|
| Um botão, analógico ou gatilho do controle na tela | aperta no gamepad virtual, como na tela local |
| Uma tecla | digita; a barra de título move a janela e a de baixo muda a largura |
| Nada (com o teclado aberto) | vira **mouse** (abaixo) |
| Nada (só o controle aberto) | nada: no meio do jogo, um clique perdido atrapalha |

Sobre a janela do teclado, as teclas ganham dos controles que ficam embaixo dela.

**Mouse pelo toque** (Configurações > Celular, *Automático*):

| Aberto | Modo | Gestos |
|---|---|---|
| Só o teclado | **touchpad** | arrastar um dedo move o ponteiro; um toque rápido é o clique esquerdo onde o ponteiro estiver; parar o dedo meio segundo e então movê-lo arrasta com o botão apertado |
| Teclado e controle juntos | **toque direto** | o ponteiro vai até o dedo e clica com o botão esquerdo ali; arrastar arrasta |
| Nos dois | | com um dedo na tela, um toque com outro dedo é o **clique direito**; dois dedos juntos **rolam** |
| Teclado e controle ocultos (modo `mouse`) | **touchpad** | a tela inteira é um touchpad: arrastar o dedo move o ponteiro, um toque rápido clica; é o que o Big Remote Play pede no wlmaker, que ignora o toque do Sunshine |

Também dá para fixar *Sempre touchpad*, *Sempre toque direto* ou desligar, e ajustar a velocidade do
touchpad. O mouse só age nos modos `exclusive` (padrão) e `mouse` (o `exclusive` que continua lendo o
celular com o teclado e o controle ocultos): no `shared` o compositor também receberia os dedos, e o
clique sairia dobrado.

<p align="center">
  <img src="docs/screenshots/configuracoes-celular.png" width="85%" alt="Configurações, seção Celular: o estado agora, Toque do celular, Mouse pelo toque, Velocidade do touchpad e a explicação do modo Automático">
  <br><sub><b>Celular</b>: o estado em palavras (atualizado na hora), o modo do toque, o modo do mouse e a
  velocidade do touchpad.</sub>
</p>

O toque chega normalizado à imagem do monitor transmitido, então o controle fica nele (`--output`, que o Big
Remote Play escolhe), e o teclado também abre nele enquanto um celular estiver conectado. Para digitar no
meio do jogo, toque no botão redondo com o teclado (no alto, ao centro do controle); o botão **Controle**, à
direita das teclas, traz o controle de volta. A troca acontece ao tirar o dedo, e o jogo continua vendo o
mesmo gamepad: nada desconecta no meio da partida.

### Digitação pelo controle físico

O leitor de controle usa evdev e libudev, o mesmo núcleo da tela de bloqueio do big-wm. Ele aceita só os
dispositivos que o udev marca como joystick e recusa os que têm teclas de letras, então nunca lê um teclado.
**Select + Start** abre ou fecha o teclado de qualquer lugar.

| Botão | Ação |
|---|---|
| Direcional / analógico esquerdo | mover o cursor (segurar repete) |
| Analógicos (modo apontar) | o esquerdo aponta na metade esquerda (azul), o direito na direita (laranja) |
| A ✕ | apertar a tecla do cursor |
| LT / RT | apertar a tecla apontada de cada lado (sem apontar: Shift / AltGr) |
| X □ | apagar |
| Y △ | espaço |
| LB L1 | Shift |
| RB R1 | próximo painel (letras, Fn, símbolos) |
| Start | Enter |
| Select | trocar o layout |
| L3 / R3 | Caps / Tab |
| B ○ | fechar o teclado |

### Tela de bloqueio

Na tela de bloqueio, o teclado é do próprio bloqueador (módulo do gtklock no Wayland, `auth_big_wm` do
xsecurelock no X11) e usa o mesmo leitor de controle deste programa. Por segurança, este programa não digita
na tela bloqueada: a senha não passa por ele. Com um controle, qualquer botão abre o teclado; direcional e
analógico movem o cursor, A aperta, X apaga, Y é espaço, LB é Shift, RB troca o layout e Start desbloqueia.
No X11, o primeiro botão também abre o diálogo da senha. **Configurações > Tela de bloqueio** abre as
preferências do bloqueio (`big-wm-lock-settings`).

### Configurações

<table>
  <tr>
    <td width="50%"><img src="docs/screenshots/configuracoes.png" alt="Configurações, seção Geral: iniciar com a sessão, tema, modo de exibição, tamanho das teclas e opacidade"></td>
    <td width="50%"><img src="docs/screenshots/configuracoes-controle.png" alt="Configurações, seção Controle físico: usar o controle no teclado, Select + Start, navegação, zona morta e o teste ao vivo dos analógicos"></td>
  </tr>
  <tr>
    <td align="center"><sub><b>Geral</b>: iniciar com a sessão, tema, <b>modo de exibição</b>, tamanho das
    teclas e opacidade.</sub></td>
    <td align="center"><sub><b>Controle físico</b>: navegação, Select + Start, zona morta e um teste ao vivo
    dos analógicos.</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/screenshots/configuracoes-teclado.png" alt="Configurações, seção Teclado: layout, janela, ficar por cima, abrir ao tocar num campo de texto, fechar ao sair, reservar o espaço, fechar depois do Enter e a repetição"></td>
    <td width="50%"><img src="docs/screenshots/configuracoes-controle-na-tela.png" alt="Configurações, seção Controle na tela: layout, novo a partir de um modelo, a prévia do controle e as opções de aparência"></td>
  </tr>
  <tr>
    <td align="center"><sub><b>Teclado</b>: layout, janela, ficar por cima e o teclado que abre sozinho.</sub></td>
    <td align="center"><sub><b>Controle na tela</b>: o layout, um modelo para criar outro, a prévia e a
    aparência do layout atual.</sub></td>
  </tr>
</table>

As seções são Geral (`general`), Teclado (`keyboard`), Controle físico (`gamepad`), Controle na tela
(`overlay`), Celular (`remote`), Jogos (`games`), Xbox Cloud Gaming (`xcloud`), Tela de bloqueio (`lock`) e
Avançado (`advanced`); `big-keyboard --settings --page=SEÇÃO` abre direto numa delas.

| Seção | Opção | Valores |
|---|---|---|
| Geral | Modo de exibição | **Independente** (padrão): teclado e controle na tela abrem juntos, cada botão do dockapp cuida do seu; **Exclusivo**: abrir um oculta o outro |
| Teclado | Janela | flutuante, com moldura (padrão); encaixada embaixo, na largura da tela |
| Teclado | Ficar por cima | como as outras janelas; por cima das janelas (padrão); por cima de tudo, até de tela cheia |
| Teclado | Abrir ao tocar num campo de texto | desligado (padrão) |
| Teclado | Fechar ao sair do campo de texto | ligado (só quando abriu sozinho) |
| Teclado | Reservar o espaço do teclado | ligado (vale no modo encaixado) |
| Teclado | Fechar depois do Enter; atraso e intervalo da repetição | desligado; 500 ms e 60 ms |
| Teclado | Restaurar o lugar e o tamanho da janela | volta para embaixo, ao centro, no tamanho das teclas |
| Jogos | Identidade do controle virtual | Big WM Virtual Gamepad (padrão) ou compatível com Xbox 360 |
| Xbox Cloud Gaming | Modo | Better xCloud no navegador (padrão) ou o controle virtual do Linux (tela de toque) |
| Avançado | Restaurar todas as preferências | volta tudo ao padrão |

As preferências ficam em `~/.config/big-keyboard/big-keyboard.conf` (GKeyFile versionado, gravação
atômica). Um arquivo ilegível é guardado como `.invalid` e o programa segue com os padrões.

**Xbox Cloud Gaming.** Para jogos que pedem controle com teclado e mouse, o programa orienta o uso do
Better xCloud (um userscript no Violentmonkey ou no Tampermonkey), que já faz essa conversão no navegador;
não há uma segunda emulação concorrendo. A seção lista os navegadores encontrados e abre a página oficial do
Better xCloud e o `xbox.com/play`. Nenhuma senha, token ou cookie do Xbox passa por este programa.

### Linha de comando

```sh
big-keyboard                       # mostra ou oculta o teclado (também --toggle, --show, --hide)
big-keyboard --gamepad             # mostra ou oculta o controle na tela
big-keyboard --edit-gamepad        # editor do controle na tela
big-keyboard --hybrid              # teclado e controle juntos
big-keyboard --settings --page=gamepad
big-keyboard --release             # solta todas as teclas e botões (emergência)
big-keyboard --remote-touch=mouse  # toque do celular: off, exclusive, mouse ou shared
big-keyboard --output=DP-1         # monitor do controle na tela (vazio = principal)
big-keyboard --daemon              # inicia oculto (autostart da sessão)
big-keyboard --quit
big-keyboard-dockapp               # o ladrilho; arraste-o para o Dock ou o Clip
```

O dockapp e as chamadas seguintes falam com a instância residente pelas ações `org.gtk.Actions` do
aplicativo (`io.github.big_windowmaker.BigKeyboard`), que é a única fonte do estado (`mode`,
`pad-connected`). `big-keyboard --help` lista as opções.

## 🆘 Ajuda e problemas

- **Uma tecla ou botão ficou apertado:** `big-keyboard --release`, o item **Soltar tudo** do menu do
  dockapp ou o botão em **Configurações > Jogos**. Fechar o teclado ou trocar o modo dele solta só as
  teclas; fechar o controle na tela solta só os botões dele.
- **O direcional do dockapp está esmaecido:** falta acesso ao `/dev/uinput`; veja
  [Permissões](#permissões-o-devuinput).
- **O controle na tela tem fundo preto no X11:** falta um compositor; o picom dá a transparência.
- **O teclado não digita no Wayland:** o compositor precisa do `zwp_virtual_keyboard_v1`. O GNOME não tem
  esse protocolo nem o layer-shell: lá o teclado e o controle na tela são janelas comuns, que ficam atrás da
  tela cheia.
- **Os emojis do painel ☺ são quadrados com o código:** falta uma fonte de emoji (o pacote depende do
  `noto-fonts-emoji`).

Limites conhecidos:

- No wlmaker, arrastar o teclado flutuante pede o wlmaker do Big WindowMaker (no de origem, o ponteiro se
  perde ao sair da superfície).
- Abrir ao tocar num campo de texto depende de o aplicativo expor a acessibilidade e do barramento AT-SPI da
  sessão; sem ele, a opção só não age (o programa não cai).
- Toque remoto: no Game Window (Big Remote Play) o celular vê só o jogo, não o controle desenhado no
  desktop; use o controle na tela do próprio Moonlight nesse modo. Touchscreens do Sunshine antigo
  (inputtino, "Touch passthrough") não são aceitos: normalizavam ao desktop inteiro.
- Toque remoto no modo `shared`: enquanto um celular estiver conectado, uma tela de toque física não opera o
  teclado nem o controle na tela (o compositor entregaria o mesmo dedo do celular de novo, e o programa
  ignora os toques que vêm por ele). No `exclusive`, o padrão, isso não acontece.
- Sem `--output`, o toque do celular vale para o monitor principal: com vários monitores, o Big Remote Play
  (ou `--output`) precisa apontar o transmitido.
- Ainda não existe teclado e mouse como controle para jogos **locais**; para o xCloud, o Better xCloud faz
  isso no navegador.
- Idiomas da interface: inglês (o texto-fonte) e português do Brasil, pelo `LANG` do sistema.

Ainda com problema? Abra uma [issue](https://github.com/big-windowmaker/big-keyboard/issues) com a sessão
(X11 ou Wayland), o modelo do controle e o que aparece no terminal ao rodar `big-keyboard --quit` e depois
`big-keyboard --daemon`.

## 🤝 Contribuir

- Código: *pull request* com `meson test` passando; leia o
  [guia de contribuição](https://github.com/big-windowmaker/.github/blob/main/CONTRIBUTING.md).
- Tradução: o texto-fonte é inglês. `meson compile -C build big-keyboard-pot` atualiza o modelo
  `po/big-keyboard.pot`, e `meson compile -C build big-keyboard-update-po` os `.po`; um idioma novo entra
  em `po/LINGUAS`.
- Interface: o `meson test` não abre janelas; as passagens pela interface (um Xvfb próprio com as entradas
  mandadas para ele) são de laboratório, registradas em [docs/qa-2026-11-14.md](docs/qa-2026-11-14.md).

| Documento | Conteúdo |
|---|---|
| [docs/arquitetura.md](docs/arquitetura.md) | Escolhas, módulos, fluxo, dockapp, segurança, Xbox Cloud Gaming |
| [docs/qa-2026-11-14.md](docs/qa-2026-11-14.md) | Testes automáticos, laboratórios X11/Wayland e desempenho |
| [CHANGELOG.md](CHANGELOG.md) | Mudanças por versão |

## 🙏 Créditos

**Mantenedores do Big WindowMaker:** Rafael Ruscher <rruscher@gmail.com> e
Barnabé Di Kartola <barnabedikartola@gmail.com>.

O leitor de controle (`src/input/big-wm-gamepad.c`) vem da tela de bloqueio do
[big-wm](https://github.com/big-windowmaker/big-wm). O protocolo `virtual-keyboard-unstable-v1.xml` é do
wlroots (licença MIT, no próprio arquivo). Referências de interação, sem código copiado: o teclado do
SteamOS, o [DroidDeck](https://github.com/Droid-Deck/DroidDeck) (GPL-3.0) e o
[Better xCloud](https://github.com/redphx/better-xcloud) (MIT). Xbox, Steam e SteamOS são marcas dos seus
donos; este é um projeto independente.

## 📄 Licença

GPL-2.0-or-later. Veja [LICENSE](LICENSE).

## 🌐 In English

**Big WM Virtual Keyboard** (package `big-keyboard`) is the on-screen keyboard of Big WindowMaker, for the
X11 (Window Maker) and Wayland (wlmaker) sessions. It offers ABNT2, US and US international layouts with
function and emoji panels, floating in a Window Maker frame or docked at the bottom, and it never takes the
focus from the application. A game controller can type on it the SteamOS way. The touch gamepad draws
semitransparent buttons over games and exposes a regular virtual gamepad (uinput), with five styles, three
button families and seven templates. A phone playing through Moonlight and Sunshine can press the keys and
the gamepad, and works as a touchpad. A two-button dock app opens the keyboard and the gamepad.

- **Install:** it ships with the Big WindowMaker ISO. On another Manjaro or BigLinux, enable the signed
  [`[big-wm]` repository](https://github.com/big-windowmaker/repo#ativar), then run
  `sudo pacman -S big-keyboard`. The virtual gamepad needs `/dev/uinput` access from `steam-devices` or
  `game-devices-udev`.
- **Build:** `meson setup build && meson compile -C build && meson test -C build`; package with
  `pkgbuild/PKGBUILD`.
- **Use:** click the Enter key of the dock app, press Select + Start on a controller, or run `big-keyboard`
  (`--gamepad` for the touch gamepad, `--settings` for the settings, `--help` for every option). The
  interface is in English and Brazilian Portuguese.

Maintainers: Rafael Ruscher and Barnabé Di Kartola. License: GPL-2.0-or-later.
