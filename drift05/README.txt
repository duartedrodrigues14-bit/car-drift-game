DRIFT REALISTA 0.5.1 - MUNDO INFINITO E PAISAGEM
================================================

Continua a base C++ / SDL2 / OpenGL 2.1 e o Nissan Silvia S15. Esta revisao
acrescenta elementos de paisagem procedural ao mundo infinito 5x5.

NOVO NA 0.5.1
- Arvores low-poly nas bermas, geradas deterministicamente por chunk.
- Rochas decorativas em pontos alternados da paisagem.
- Pequenas cristas/montanhas low-poly para enquadrar a estrada.
- Rails metalicos dos dois lados da estrada, com postes regulares.
- Vegetacao, rochas, montanhas e rails acompanham o streaming dos 25 chunks.
- A mesma seed e coordenada de chunk reproduz a mesma paisagem.
- Mantem retas, curvas, subidas, descidas e continuidade entre chunks.

MUNDO E CHUNKS
- 25 chunks ativos numa grelha 5x5 centrada no jogador.
- Cada chunk mede 100 x 100 m e contem 5 x 5 celulas de terreno.
- Cada celula mede 20 x 20 m.
- Chunks fora da grelha ativa deixam de ser desenhados.
- A estrada e a altura continuam a ser funcoes deterministicas da coordenada Z.

LIMITES VISUAIS DESTA REVISAO
- Arvores, rochas e montanhas sao geometria low-poly simples, nao modelos 3D
  detalhados nem vegetacao animada.
- Os rails sao segmentos geometricos simples; ainda nao existe colisao fisica
  contra rails, rochas ou arvores.
- A paisagem e gerada em tempo real e nao e guardada em disco.

CONTROLOS
W/S ou setas: acelerar/travar
A/D ou setas: virar
Q/E: reduzir/aumentar mudanca
ESPACO: travão de mão
1: luzes
R: reiniciar
ESC: sair

GARAGEM INICIAL
Setas cima/baixo: escolher altura dianteira, altura traseira, camber dianteiro
ou camber traseiro. Esquerda/direita: ajustar. ENTER: conduzir. BACKSPACE:
repor valores.

TESTE DO GERADOR
O teste isolado esta em tests/track_world_test.cpp. Pode ser compilado com:
  g++ -std=c++14 tests/track_world_test.cpp source/TrackWorld.cpp -o track_world_test
  ./track_world_test

COMPILACAO WINDOWS
Requer CMake, compilador C++ e SDL2 Development + OpenGL.
Executar build_windows.bat num Developer Command Prompt do Visual Studio.
O executavel completo ainda nao foi produzido nem validado neste ambiente.
A compatibilidade Windows 7 ainda precisa de teste com toolchain e SDL2 antigos.

MODELO 3D
1999 Nissan Silvia S15 Spec-S Aero — Ddiaz Design
Sketchfab: https://sketchfab.com/3d-models/1999-nissan-silvia-s15-spec-s-aero-b520fe10c0374d168ab349dc6528e5af
Licença: CC BY-NC-SA 4.0
https://creativecommons.org/licenses/by-nc-sa/4.0/
Atribuição e partilha pela mesma licença são obrigatórias; utilização comercial
não é permitida pela licença do modelo.

GERAR O EXECUTAVEL WINDOWS (AUTOMATICO PELO GITHUB)
1. Extrai a pasta drift05 e envia o seu conteudo para um repositorio GitHub.
2. Abre o separador Actions.
3. Escolhe "Build Drift Realista Windows" e carrega em Run workflow.
4. Quando terminar, abre o workflow concluido e descarrega o artifact
   DriftRealista-0.5.1-Windows-32bit.
5. Extrai o ZIP e inicia DriftRealista.exe. Mantem SDL2.dll e a pasta assets
   junto do executavel.

O workflow compila uma versao Win32 (32 bits). A compatibilidade com Windows 7
nao esta garantida: o runner e as bibliotecas atuais podem exigir uma versao
mais recente do Windows. Para garantir Windows 7 sera necessario testar numa
maquina Windows 7 real e, se necessario, usar uma toolchain e SDL2 compativeis.
