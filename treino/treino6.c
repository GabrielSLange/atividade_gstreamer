#include <gst/gst.h>
#include <stdlib.h>

// Treino 6 cria e executa uma pipeline que recebe o áudio e o vídeo do Treino 5 (MPEG-TS via UDP), separa os dois fluxos e toca cada um.
// Uso: treino6 [porta]   (padrão: 5000)
//
//   udpsrc -> tsdemux --(vídeo)--> queue -> h264parse -> avdec_h264 -> videoconvert -> autovideosink
//                     \-(áudio)--> queue -> aacparse -> avdec_aac -> audioconvert -> audioresample -> autoaudiosink
//
// O tsdemux só descobre quais fluxos existem depois de ler os primeiros pacotes. Por isso ele começa sem saídas (pads),
// e a ligação com os ramos de vídeo e de áudio é feita numa função (callback) que o GStreamer chama quando uma saída
// aparece: o sinal "pad-added". É o chamado pad dinâmico.
//
// A queue no começo de cada ramo põe o vídeo e o áudio em threads separadas. Sem ela, um ramo que fica esperando o
// relógio (como o áudio) trava o tsdemux e o outro ramo quase não recebe dados (o vídeo não aparece).

// Primeiro elemento de cada ramo (globais para o callback poder usar)
static GstElement *filaVideo = NULL;
static GstElement *filaAudio = NULL;

// Chamada pelo GStreamer sempre que o tsdemux cria uma saída (uma para o vídeo e outra para o áudio)
static void ao_criar_pad(GstElement *demux, GstPad *pad, gpointer dados)
{
    // Descobrir o tipo do fluxo pelas caps do pad
    GstCaps *caps = gst_pad_query_caps(pad, NULL);
    const gchar *tipo = gst_structure_get_name(gst_caps_get_structure(caps, 0));

    // Escolher o ramo certo para esse tipo
    GstElement *destino = NULL;
    if (g_str_has_prefix(tipo, "video/x-h264"))
    {
        destino = filaVideo;
    }
    else if (g_str_has_prefix(tipo, "audio/mpeg"))
    {
        destino = filaAudio;
    }

    // Ligar a saída do tsdemux na entrada (sink) do ramo escolhido
    if (destino != NULL)
    {
        GstPad *sink = gst_element_get_static_pad(destino, "sink");
        if (!gst_pad_is_linked(sink) && gst_pad_link(pad, sink) == GST_PAD_LINK_OK)
        {
            g_print("Fluxo ligado: %s\n", tipo);
        }
        gst_object_unref(sink);
    }

    gst_caps_unref(caps);
}

int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);

    // Argumentos passados no comando
    int porta = argc > 1 ? atoi(argv[1]) : 5000;

    // Criar elementos do pipeline
    GstElement *pipeline = gst_pipeline_new("pipeline");
    GstElement *udp = gst_element_factory_make("udpsrc", "udp");
    GstElement *demux = gst_element_factory_make("tsdemux", "demux");
    // Ramo do vídeo
    filaVideo = gst_element_factory_make("queue", "filaVideo");
    GstElement *parseVideo = gst_element_factory_make("h264parse", "parseVideo");
    GstElement *decVideo = gst_element_factory_make("avdec_h264", "decVideo");
    GstElement *conversaoVideo = gst_element_factory_make("videoconvert", "convVideo");
    GstElement *saidaVideo = gst_element_factory_make("autovideosink", "saidaVideo");
    // Ramo do áudio
    filaAudio = gst_element_factory_make("queue", "filaAudio");
    GstElement *parseAudio = gst_element_factory_make("aacparse", "parseAudio");
    GstElement *decAudio = gst_element_factory_make("avdec_aac", "decAudio");
    GstElement *conversaoAudio = gst_element_factory_make("audioconvert", "convAudio");
    GstElement *resample = gst_element_factory_make("audioresample", "resample");
    GstElement *saidaAudio = gst_element_factory_make("autoaudiosink", "saidaAudio");

    // Checar se algum veio null
    if (!pipeline || !udp || !demux || !filaVideo || !parseVideo || !decVideo || !conversaoVideo || !saidaVideo || !filaAudio || !parseAudio || !decAudio || !conversaoAudio || !resample || !saidaAudio)
    {
        g_printerr("Erro ao criar elementos do pipeline.\n");
        return 1;
    }

    // Configurar os elementos da pipeline: o udpsrc entrega bytes crus, as caps dizem que é MPEG-TS
    GstCaps *caps = gst_caps_from_string("video/mpegts,systemstream=true");
    g_object_set(udp, "port", porta, "caps", caps, NULL);
    gst_caps_unref(caps);

    // Adicionar elementos ao pipeline
    gst_bin_add_many(GST_BIN(pipeline), udp, demux, filaVideo, parseVideo, decVideo, conversaoVideo, saidaVideo, filaAudio, parseAudio, decAudio, conversaoAudio, resample, saidaAudio, NULL);

    // Linkar elementos do pipeline: o demux NÃO é ligado aos ramos aqui (pads dinâmicos), só o udp nele
    if (!gst_element_link(udp, demux) ||
        !gst_element_link_many(filaVideo, parseVideo, decVideo, conversaoVideo, saidaVideo, NULL) ||
        !gst_element_link_many(filaAudio, parseAudio, decAudio, conversaoAudio, resample, saidaAudio, NULL))
    {
        // Se não conseguir linkar, printa erro e libera memória
        g_printerr("Erro ao linkar elementos do pipeline.\n");
        gst_object_unref(pipeline);
        return 1;
    }

    // Pedir ao GStreamer para chamar ao_criar_pad quando o demux criar uma saída
    g_signal_connect(demux, "pad-added", G_CALLBACK(ao_criar_pad), NULL);

    // Iniciar o pipeline
    gst_element_set_state(pipeline, GST_STATE_PLAYING);
    g_print("Recebendo na porta UDP %d (Ctrl+C para sair)\n", porta);

    // Esperar indefinidamente até que o pipeline termine ou ocorra um erro
    GstBus *busao = gst_element_get_bus(pipeline);
    GstMessage *message = gst_bus_timed_pop_filtered(busao, GST_CLOCK_TIME_NONE, GST_MESSAGE_ERROR | GST_MESSAGE_EOS);

    // Variável para armazenar o código de retorno
    int codigo = 0;

    if (message && GST_MESSAGE_TYPE(message) == GST_MESSAGE_ERROR)
    {
        GError *erro = NULL;
        gst_message_parse_error(message, &erro, NULL);
        g_printerr("Erro no pipeline: %s\n", erro->message);
        g_error_free(erro);
        codigo = 1;
    }

    // Limpar e liberar memória
    if (message != NULL)
    {
        gst_message_unref(message);
    }
    gst_object_unref(busao);
    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(pipeline);

    return codigo;
}
