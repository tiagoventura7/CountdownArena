# Countdown Arena

Plugin FFGL (fonte) para **Resolume Arena / Avenue 7** que gera uma contagem decrescente animada — feita para cultos, aberturas de espetáculo, passagem de ano, lançamentos, intervalos, casamentos e conferências.

Funciona em **Windows (64-bit)** e **macOS (Apple Silicon e Intel, 10.15+)**. Não precisa de conta, licença nem internet.

## Instalação

**Windows:** copia `CountdownArena.dll` para a pasta de efeitos extra do Resolume, por exemplo `Documents\Resolume Arena\Extra Effects` (ou outra pasta definida em *Preferences → Video → FFGL plugin folders*). Reinicia o Resolume.

**macOS:** copia `CountdownArena.bundle` para `~/Documents/Resolume Arena/Extra Effects`. Se o macOS bloquear o plugin, corre no Terminal:
`xattr -dr com.apple.quarantine ~/Documents/Resolume\ Arena/Extra\ Effects/CountdownArena.bundle`

No Resolume aparece em **Sources → Countdown Arena**. Arrasta para um clip.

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
- **Restart On Show** — reinicia sempre que o clip volta a ser disparado.

Alterar a duração enquanto a contagem corre ajusta o tempo que falta (ex.: de 5 para 7 minutos acrescenta 2 minutos).

## Visual

- **12 cenas**: Neon, Pink neon, Split-flap (painel de aeroporto), Liquid metal, Particles, Minimal, Synthwave, Cinema, Aurora, LED board, Gold gala, Party.
- **18 paletas** + **Custom** (cor própria em *Custom Color*).
- **Transições entre números**: cintilação de néon, fluxo de metal, partículas que se desfazem e recompõem, virar de cartões (split-flap), rolar, zoom, fade, corte.
- **Number Style**, **Transition** e **Background** podem ser trocados à parte da cena.
- **Background**: o da cena, cor sólida (*Bg Color*), **transparente** (para pôr por cima de vídeo) ou qualquer um dos 12 fundos animados.
- Qualquer formato de saída: 16:9, ultrawide/LED, vertical. Os números encolhem sozinhos para caber.

## Texto e fontes

- **Above Numbers / Below Numbers** — legendas por cima e por baixo, sempre centradas com os números.
- **Number Font / Text Font / Zero Font** — escreve o nome de uma fonte instalada no sistema (ex.: `Bahnschrift`, `Arial Black`, `Bebas Neue`, `Helvetica Neue Light`) ou o caminho completo de um `.ttf/.otf`. Vazio = fonte da cena. Se a fonte não existir, usa a seguinte da lista da cena.
- Acentos e `ç` funcionam.

## Drama

- **Tension** / **Tension Start** — a partir de X segundos antes do fim, as cores aquecem, o brilho aumenta e o ecrã pulsa a cada segundo.
- **Last 10 s** — nos últimos 10 segundos os números crescem, tremem (*Shake*) e as margens pulsam.

## Momento zero

- **Zero Effect**: explosão de luz, flash, transformação (onda de choque) ou confettis.
- **Zero Shows**: texto (*Zero Text*, por defeito `AGORA!`), logótipo PNG com transparência (*Logo*), ambos ou nada.
- **Zero Hold**: quanto tempo o momento zero fica no ecrã (0 = para sempre).
- **After Zero**: contar o atraso (`+0:12`), ficar em `0:00`, desaparecer ou recomeçar (loop).
- **Zero On Beat** — o relógio acerta o passo (no máximo ±20%, só no último minuto e meio) para que o zero caia exatamente no primeiro tempo de um compasso do BPM do Resolume.

## Mensagens programadas

Até 3 mensagens (*Message 1..3*) que aparecem sozinhas a um tempo definido (*Message N At*, ex.: `1:00`, `0:30`), com fade, durante *Message Time* segundos. Em modo cronómetro, o tempo é o decorrido.

## Diferenças em relação ao VJLAB Countdown

Este plugin foi escrito de raiz e cobre as mesmas funções. Não tem o painel web com miniaturas e linha temporal: tudo se controla pelos parâmetros normais do Resolume (que também se podem guardar em presets e mapear por MIDI/OSC). As fontes escrevem-se pelo nome em vez de se escolherem numa lista.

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
