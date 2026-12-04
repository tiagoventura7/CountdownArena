# Countdown Arena

Plugin FFGL (fonte) para **Resolume Arena / Avenue 7** que gera uma contagem decrescente animada — feita para cultos, aberturas de espetáculo, passagem de ano, lançamentos, intervalos, casamentos e conferências.

Funciona em **Windows (64-bit)** e **macOS (Apple Silicon e Intel, 10.15+)**. Não precisa de conta, licença nem internet.

![Countdown Arena — passagem de ano](docs/images/zero-new-year.jpg)

[Ver todas as cenas ↓](#galeria) · [Descarregar a última versão](https://github.com/tiagoventura7/CountdownArena/releases/latest)

## Instalação

**Windows:** copia `CountdownArena.dll` para a pasta de efeitos extra do Resolume, por exemplo `Documents\Resolume Arena\Extra Effects` (ou outra pasta definida em *Preferences → Video → FFGL plugin folders*). Reinicia o Resolume.

**macOS:** copia `CountdownArena.bundle` para `~/Documents/Resolume Arena/Extra Effects`. Se o macOS bloquear o plugin, corre no Terminal:
`xattr -dr com.apple.quarantine ~/Documents/Resolume\ Arena/Extra\ Effects/CountdownArena.bundle`

No Resolume aparece em **Sources → Countdown Arena**. Arrasta para um clip.

## Galeria

*Imagens geradas pelo próprio plugin (960×540). Legendas e textos são parâmetros — escreve os teus.*

### Clássicas
| | | |
|:-:|:-:|:-:|
| ![Neon](docs/images/scene-neon.jpg) | ![Pink neon](docs/images/scene-pink-neon.jpg) | ![Split-flap](docs/images/scene-split-flap.jpg) |
| **Neon** | **Pink neon** | **Split-flap** |
| ![Liquid metal](docs/images/scene-liquid-metal.jpg) | ![Particles](docs/images/scene-particles.jpg) | ![Minimal](docs/images/scene-minimal.jpg) |
| **Liquid metal** | **Particles** | **Minimal** |
| ![Synthwave](docs/images/scene-synthwave.jpg) | ![Cinema](docs/images/scene-cinema.jpg) | ![Aurora](docs/images/scene-aurora.jpg) |
| **Synthwave** | **Cinema** | **Aurora** |
| ![LED board](docs/images/scene-led-board.jpg) | ![Gold gala](docs/images/scene-gold-gala.jpg) | ![Party](docs/images/scene-party.jpg) |
| **LED board** | **Gold gala** | **Party** |

### Natal e passagem de ano
| | | |
|:-:|:-:|:-:|
| ![Christmas](docs/images/scene-christmas.jpg) | ![Candy cane](docs/images/scene-candy-cane.jpg) | ![Snowy night](docs/images/scene-snowy-night.jpg) |
| **Christmas** | **Candy cane** | **Snowy night** |
| ![New Year](docs/images/scene-new-year.jpg) | ![Champagne](docs/images/scene-champagne.jpg) | ![Disco](docs/images/scene-disco.jpg) |
| **New Year** | **Champagne** | **Disco** |

### Corporate
| | | |
|:-:|:-:|:-:|
| ![Keynote](docs/images/scene-keynote.jpg) | ![Progress ring](docs/images/scene-progress-ring.jpg) | ![Tech launch](docs/images/scene-tech-launch.jpg) |
| **Keynote** | **Progress ring** | **Tech launch** |
| ![Gradient flow](docs/images/scene-gradient-flow.jpg) | ![Clean light](docs/images/scene-clean-light.jpg) | ![Geometric](docs/images/scene-geometric.jpg) |
| **Gradient flow** | **Clean light** | **Geometric** |

### Momento zero e transições
| | | |
|:-:|:-:|:-:|
| ![New Year — fogo de artifício](docs/images/zero-new-year.jpg) | ![Christmas — confettis](docs/images/zero-christmas.jpg) | ![Neon — explosão de luz](docs/images/zero-neon.jpg) |
| **New Year — fogo de artifício** | **Christmas — confettis** | **Neon — explosão de luz** |
| ![Clean light — BEM-VINDOS](docs/images/zero-clean-light.jpg) | ![Split-flap a virar os cartões](docs/images/split-flap-flip.jpg) |
| **Clean light — BEM-VINDOS** | **Split-flap a virar os cartões** |

## Modos

| Mode | O que faz |
|---|---|
| Countdown | Conta a duração (Hours / Minutes / Seconds). |
| To time | Conta até uma hora exata, pelo relógio do computador. *Target Time*: `19:30`, `19:30:15`, `2026-12-31 23:59` ou `31/12/2026 23:59:59`. Uma hora já passada passa para o dia seguinte. |
| Stopwatch | Cronómetro a subir. |
| Clock | Mostra a hora atual. |

**Format:** Auto, H:MM:SS, MM:SS, só segundos, M:SS.t (décimas) ou com dias (`3d 04:12:00`, útil para contagens longas).

## Controlos (mapeáveis por MIDI / OSC / teclado no Resolume)

- **Start/Pause** — inicia ou pausa (se *Auto Start* estiver desligado, a contagem espera por este botão).
- **Restart** — volta ao início.
- **+1 min / -1 min** — acrescenta ou tira um minuto em direto.
- **Rehearse End** — ensaia o final: mostra os últimos 15 s, o momento zero e volta sozinho à contagem real (que continua a correr por trás).
- **Surprise** — escolhe uma cena e paleta ao acaso.
- **Start On Trigger** — o que acontece quando clicas no clip ou na coluna:
  - *Restart* (por defeito): começa sempre do início e arranca, mesmo com *Auto Start* desligado.
  - *Resume*: continua de onde ficou e arranca; o tempo em que o clip esteve parado não conta.
  - *Off*: o relógio continua a correr mesmo com o clip parado (útil para horários reais).

  O plugin deteta o disparo quando o clip volta a tocar depois de ter estado parado (o Resolume só desenha os clips que estão a tocar). Para reiniciar um clip que já está a tocar, usa o botão *Restart* (mapeável por MIDI/teclado).
- **Restart On Show** — opção antiga, equivalente a *Start On Trigger = Restart* sem forçar o arranque.

Alterar a duração enquanto a contagem corre ajusta o tempo que falta (ex.: de 5 para 7 minutos acrescenta 2 minutos).

## Visual

- **24 cenas**: Neon, Pink neon, Split-flap (painel de aeroporto), Liquid metal, Particles, Minimal, Synthwave, Cinema, Aurora, LED board, Gold gala, Party e as festivas:
  - **Christmas** — luzes de Natal a cintilar, números dourados/vermelhos, confettis e `FELIZ NATAL!` no zero
  - **Candy cane** — números às riscas de bengala de Natal, noite com neve a cair
  - **Snowy night** — números de vidro sobre colinas com neve, pinheiros e lua
  - **New Year** — fogo de artifício sobre a cidade, cartões a virar, `FELIZ {ano}!` e fogo de artifício no zero
  - **Champagne** — bolhas de champanhe a subir, `FELIZ ANO NOVO!`
  - **Disco** — reflexos de bola de espelhos e feixes de luz
  e as corporate:
  - **Keynote** — gradiente escuro com um varrimento de luz lento, números finos, `BEM-VINDOS` no zero
  - **Progress ring** — anel de progresso à volta dos números que se vai esvaziando até ao zero
  - **Tech launch** — grelha de circuito com impulsos de dados, barra de progresso
  - **Gradient flow** — gradiente de cores da marca em movimento (troca a paleta ou usa *Custom* com a cor da marca)
  - **Clean light** — fundo claro com números escuros, para eventos com identidade clara; barra de progresso
  - **Geometric** — formas geométricas a rodar devagar, cartões a virar
- **28 paletas** (incluindo Christmas, Snow, New Year Gold, Champagne, Disco, Corporate Blue, Brand Purple, Daylight, Teal, Graphite) + **Custom** (cor própria em *Custom Color*).
- **Transições entre números**: cintilação de néon, fluxo de metal, partículas que se desfazem e recompõem, virar de cartões (split-flap), rolar, zoom, fade, corte.
- **Number Style**, **Transition** e **Background** podem ser trocados à parte da cena.
- **Background**: o da cena, cor sólida (*Bg Color*), **transparente** (para pôr por cima de vídeo) ou qualquer um dos 22 fundos animados (neve, fogo de artifício, luzes de Natal, champanhe, disco, keynote, circuito, gradiente, geométrico, claro, …).
- **Progress**: anel ou barra de progresso que mostra quanto falta (*Scene*, *None*, *Ring*, *Bar*). Em modo *To time* conta a partir do momento em que a hora foi definida; no relógio e cronómetro mostra os segundos do minuto.
- Qualquer formato de saída: 16:9, ultrawide/LED, vertical. Os números encolhem sozinhos para caber.

## Texto e fontes

- **Above Numbers / Below Numbers** — legendas por cima e por baixo, sempre centradas com os números.
- **Number Font / Text Font / Zero Font** — escreve o nome de uma fonte instalada no sistema (ex.: `Bahnschrift`, `Arial Black`, `Bebas Neue`, `Helvetica Neue Light`) ou o caminho completo de um `.ttf/.otf`. Vazio = fonte da cena. Se a fonte não existir, usa a seguinte da lista da cena.
- Acentos e `ç` funcionam. Se a fonte escolhida não tiver uma letra, essa letra sai com a fonte interna.
- **`{ano}`** em qualquer texto (legendas, mensagens, Zero Text) é trocado pelo ano em que a contagem chega a zero — `CONTAGEM PARA {ano}` mostra `2027` durante os últimos minutos de 2026.

### Passagem de ano em 3 passos
1. *Scene* → **New Year** (ou Champagne).
2. *Mode* → **To time**, *Target Time* → `00:00` (é sempre a próxima meia-noite; também aceita `2027-01-01 00:00`).
3. *Above Numbers* → `CONTAGEM PARA {ano}`. No zero aparece `FELIZ 2027!` com fogo de artifício.

## Drama

- **Tension** / **Tension Start** — a partir de X segundos antes do fim, as cores aquecem, o brilho aumenta e o ecrã pulsa a cada segundo. Para eventos corporate mais sóbrios, baixa *Tension* para 0 (mantém as cores da marca até ao fim).
- **Last 10 s** — nos últimos 10 segundos os números crescem, tremem (*Shake*) e as margens pulsam.

## Momento zero

- **Zero Effect**: o da cena (*Scene*, por defeito), explosão de luz, flash, transformação (onda de choque), confettis ou **fogo de artifício**.
- **Zero Shows**: texto (*Zero Text*, por defeito `AGORA!` — nas cenas festivas, enquanto ficar `AGORA!`, aparece o texto da cena, ex. `FELIZ NATAL!`), logótipo PNG com transparência (*Logo*), ambos ou nada.
- **Logo Size**: tamanho do logótipo em percentagem (10%–300%, por defeito 100%). Fica sempre dentro do ecrã; com texto + logo, o texto não é empurrado para fora.
- **Zero Hold**: quanto tempo o momento zero fica no ecrã (0 = para sempre).
- **After Zero**: contar o atraso (`+0:12`), ficar em `0:00`, desaparecer ou recomeçar (loop).
- **Zero On Beat** — o relógio acerta o passo (no máximo ±20%, só no último minuto e meio) para que o zero caia exatamente no primeiro tempo de um compasso do BPM do Resolume.

## Mensagens programadas

Até 3 mensagens (*Message 1..3*) que aparecem sozinhas a um tempo definido (*Message N At*, ex.: `1:00`, `0:30`), com fade, durante *Message Time* segundos. Em modo cronómetro, o tempo é o decorrido.

## Registo de diagnóstico

Fontes encontradas, logótipos carregados e erros ficam em
`%TEMP%\CountdownArena.log` (Windows) ou `~/Library/Logs/CountdownArena.log` (macOS).

## Compilar

```
cmake -S . -B build              # Windows: -A x64   macOS: -G Xcode
cmake --build build --config Release
```

Cross-compilação do DLL Windows a partir de Linux (MinGW):
```
cmake -S . -B build-win -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-win
```

Testes (Linux/macOS): `-DCDA_BUILD_TESTS=ON`, depois `build/timer_tests` e
`CDA_FRAME_DT=0.0333 build/test_host build/CountdownArena.so 640 360 tests/smoke.txt` (gera imagens `.ppm`).

O GitHub Actions (`.github/workflows/build.yml`) compila Windows e macOS (universal, assinado ad-hoc), corre os testes e, com uma tag `v*`, cria a release com os dois zips.
