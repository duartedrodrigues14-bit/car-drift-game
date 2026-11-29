DRIFT REALISTA 0.5.0 - GERACAO PROCEDURAL INFINITA
==================================================

O mundo e uma estrada procedural sem fim, orientada inicialmente ao longo do
+Z. O centro da estrada e a altura sao funcoes deterministicas da coordenada Z.
Assim, os pontos de ligacao entre chunks nunca dependem da ordem de carregamento.

CHUNKS
- 25 chunks ativos numa grelha 5x5 centrada no jogador.
- Cada chunk mede 100 x 100 metros.
- Cada chunk contem 5 x 5 celulas de terreno.
- Cada celula mede 20 x 20 metros.
- Ao mudar de chunk, a grelha ativa e reconstruida e os chunks distantes saem.
- A seed de cada chunk e estavel para as mesmas coordenadas.

ESTRADA
- Retas e curvas criadas por waypoints suaves a cada 220 metros.
- Largura aproximada de 9,6 metros.
- Subidas e descidas por waypoints de altura a cada 260 metros, com ondulacao
  adicional de menor escala.
- Geometria da estrada amostrada a cada 3 metros e continua entre chunks.
- Marcacoes centrais e linhas laterais acompanham a curvatura.

FISICA
- O eixo dianteiro do carro passa a ser +Z, alinhado com o modelo Silvia S15.
- A inclinacao longitudinal da estrada altera a aceleracao (gravidade em subida
  e descida).
- Sair da estrada reduz a forca disponivel e a aderencia.

LIMITES DESTA VERSAO
- O terreno e uma faixa de paisagem simples; ainda nao ha montanhas 3D detalhadas,
  barreiras, trafego, edificios ou pontos de interesse.
- A estrada infinita e gerada por funcoes deterministicas, sem guardar cada
  chunk em disco.
- A fisica continua a ser um modelo leve; a altura do terreno nao e ainda uma
  simulacao completa de suspensao vertical e contacto individual de cada pneu.

PAISAGEM 0.5.1
- Arvores low-poly e rochas posicionadas deterministicamente em cada chunk.
- Cristas de montanha decorativas em ambos os lados da estrada.
- Rails laterais com postes a cada 4 metros.
- Todos os elementos decorativos sao redesenhados apenas para os chunks ativos.
- Colisoes com vegetacao, rochas e rails ainda nao estao implementadas.
