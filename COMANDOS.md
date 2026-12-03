# Comandos

Tudo no PowerShell, **na pasta do projeto** (a raiz, onde está o `flags.txt`).

## Compilar

```powershell
gcc treino\treino1.c -o treino\treino1 '@flags.txt'
```

## Rodar (o parâmetro vai aqui)

```powershell
.\treino\treino1 523
```

O `523` é o parâmetro (`argv[1]` no código). O comando do `gcc` não leva parâmetro.

## Compilar e rodar juntos

```powershell
gcc treino\treino1.c -o treino\treino1 '@flags.txt'; .\treino\treino1 523
```

Se o `gcc` der erro, o programa antigo roda do mesmo jeito. Leia o erro primeiro.

## O que é cada parte

| Parte | Significado |
|---|---|
| `gcc` | compilador |
| `treino\treino1.c` | arquivo que será compilado |
| `-o treino\treino1` | nome do programa gerado (o `.exe` é colocado sozinho) |
| `'@flags.txt'` | lê as opções do arquivo `flags.txt`: `-Wall` e as pastas e bibliotecas do GStreamer. As aspas são por causa do PowerShell |

Outro programa: troque só o nome (`treino2`, `prova`, etc.) nos dois lugares.

## Se o flags.txt não existir (por exemplo, na prova)

Criar o arquivo:

```powershell
cmd /c "pkg-config --cflags --libs gstreamer-1.0 > flags.txt"
```

Esse comando pergunta ao GStreamer onde estão os headers e as bibliotecas. Depois compile com o `-Wall` no comando, porque o arquivo gerado não o tem:

```powershell
gcc -Wall treino\treino1.c -o treino\treino1 '@flags.txt'
```

O arquivo existe porque o caminho do GStreamer tem espaço (`Program Files`) e o PowerShell sozinho não aguenta.

Se o programa usar outra biblioteca do GStreamer (como `appsrc`), junte o nome dela:

```powershell
cmd /c "pkg-config --cflags --libs gstreamer-1.0 gstreamer-app-1.0 > flags.txt"
```

## Receptor de teste (para testar um transmissor RTP)

Abra **outro terminal** e deixe este rodando. Ele escuta a porta 5000 e toca o áudio recebido:

```powershell
gst-launch-1.0 udpsrc port=5000 caps="application/x-rtp,media=audio,clock-rate=44100,encoding-name=L16,channels=2,payload=96" ! rtpjitterbuffer latency=200 ! rtpL16depay ! audioconvert ! audioresample ! autoaudiosink
```

Depois rode o transmissor no primeiro terminal. **Ctrl+C** encerra os dois.

Se a porta for outra, troque o `port=5000`. O `audioresample` é necessário: sem ele dá `not-negotiated`, porque a placa de som pode não aceitar 44100 Hz.

## Qual treino usar

| Preciso de... | Treino |
|---|---|
| Tocar um tom (pipeline mínima, bus, argumentos) | 1 |
| Transmitir áudio por RTP/UDP | 2 |
| Receber áudio RTP com jitter buffer | 3 |
| Tocar vídeo e áudio de arquivos, mudar FPS, tamanho e cor (`gst_parse_launch`) | 4 |
| Transmitir áudio e vídeo juntos (dois ramos num `mpegtsmux`) | 5 |
| Receber com `tsdemux`, pads dinâmicos e `queue` | 6 |
| Transmitir e **exibir o vídeo na tela ao mesmo tempo** (`tee` + `queue`) | 7 |
| Janela (GTK) com campos e botões | não tem treino aqui: veja `src/servidor.c` e `src/cliente.c` na branch `atividade-final-streaming` no GitHub |

## VS Code: F6

Compila e roda, sem parâmetro. O `.exe` vai para `treino\output\`. A configuração está em `.vscode\`.

## Erros comuns

| Mensagem | Causa |
|---|---|
| `gst/gst.h: No such file or directory` | faltou o `'@flags.txt'` no comando, ou o `flags.txt` não está na pasta onde você está |
| `undefined reference to 'g_...'` | mesma coisa, faltaram as bibliotecas |
| `No such file or directory` no `.c` | você não está na raiz do projeto |
| `Permission denied` ao gerar o `.exe` | o programa ainda está rodando: feche ou use Ctrl+C |
| muitos erros de uma vez | leia só o primeiro, os outros costumam ser consequência |
| `expected ',' or ';'` | falta `;` ou fecha parêntese na linha de cima |

Programa que roda sem parar (RTP, receptor): **Ctrl+C** encerra.
