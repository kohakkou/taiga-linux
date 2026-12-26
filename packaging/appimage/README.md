# AppImage do Taiga (build não oficial para Linux)

## Gerar

Precisa de `podman` (ou `docker`, com `CONTAINER_ENGINE=docker`) e dos submódulos:

```sh
git submodule update --init
./packaging/appimage/build.sh
```

O resultado fica em `dist/Taiga-<versão>-x86_64.AppImage`. A versão vem da última tag `.linux.N`
(com `-dirty` se houver mudanças não commitadas), ou do argumento:
`./packaging/appimage/build.sh 2.0.0-alpha.linux.3`.

O build roda inteiro dentro de um container AlmaLinux 9, com Qt 6.12.1 oficial (`aqtinstall`) e
GCC 16 (`gcc-toolset-16`). **Não gere o AppImage com o Qt do sistema:** no CachyOS as bibliotecas
são compiladas para Zen 4 e causariam `SIGILL` (instrução ilegal) em outras CPUs, e a glibc do
sistema é nova demais para outras distros.

Os objetos compilados ficam no volume `taiga-appimage-ccache`, e o próximo build só recompila o que
mudou. Para começar do zero: `podman volume rm taiga-appimage-ccache`.

## Requisitos para rodar

- Linux x86-64 com glibc 2.34 ou mais nova: Ubuntu 22.04+, Debian 12+, Linux Mint 21+, Fedora 35+,
  Arch etc. Testado com sucesso em Ubuntu 22.04, Debian 12, Fedora 45 e CachyOS (2026-12-08).
- CPU x86-64-v2 (qualquer Intel ou AMD de 2009 em diante).
- Não precisa de `libfuse2`: o runtime do AppImage já traz o FUSE embutido.

## Para quem vai usar

1. Baixe o arquivo, dê permissão de execução (`chmod +x Taiga-*.AppImage`) e abra.
2. Para o Taiga aparecer no menu de aplicativos, use um integrador de AppImage, como o
   [Gear Lever](https://flathub.org/apps/it.mijorus.gearlever).
3. O Taiga detecta os players via MPRIS e, nos que não têm MPRIS, pelo arquivo aberto e pelo
   título da janela:
   - mpv, Haruna, VLC, SMPlayer e Celluloid funcionam sem nada extra. Com o plugin `mpv-mpris`, o
     Taiga também sabe quando o mpv está pausado.
   - Navegadores (Firefox, Chrome, Chromium, Brave, LibreWolf,
     Opera, Vivaldi, Waterfox): ative a detecção de
     streaming nas configurações.
   - Players fora do `players.anisthesia` (o do Anisthesia e o de `src/resources/linux/`) não são
     reconhecidos.
4. No GNOME, o ícone na bandeja precisa da extensão "AppIndicator and KStatusNotifierItem Support".
5. Os dados ficam em `~/.local/share/erengy/taiga/data`.

## Limitações conhecidas

- Pausar a contagem quando o player perde o foco, e ler títulos de janelas, só funciona no KDE
  Plasma 6 e no X11. Nos outros compositores Wayland (GNOME, Sway, Hyprland etc.) não há API
  genérica para isso, e o player é sempre considerado em foco.
- O estilo padrão é o Fusion, como no Windows. Dentro de um AppImage, o Qt não carrega os plugins
  de estilo do sistema (por exemplo o Breeze do KDE).
- A barra de título segue o tema do sistema, mesmo com outro esquema de cores escolhido no Taiga.
- Sem integração (passo 2), aparece no log um aviso `Failed to register with host portal`.
  Ele é inofensivo.
