#include <gst/gst.h>
#include <stdlib.h>

// Treino 7 cria e executa uma pipeline que transmite áudio e vídeo juntos via UDP (MPEG-TS) e, ao mesmo tempo, exibe o vídeo em uma janela na própria máquina.
// Uso: treino7 [host] [porta]   (padrão: 127.0.0.1 5000). Para receber: Treino 6 (ou VLC em udp://@:5000).
//
//                                          +-> queue -> autovideosink                (exibe na tela)
//   videotestsrc -> videoconvert -> tee ---+
//                                          +-> queue -> x264enc -> h264parse ---+
//                                                                               +-> mpegtsmux -> udpsink
//   audiotestsrc -> audioconvert -> audioresample -> avenc_aac -> aacparse -----+
//
// O tee DUPLICA o vídeo em dois ramos: um vai para a tela e o outro para a rede.
// Cada ramo depois do tee começa com uma queue, que o coloca em uma thread própria. Sem ela, um ramo que fica
// esperando o relógio (como a tela) trava o outro e a transmissão não anda.
int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);

    // Argumentos passados no comando
    const gchar *host = argc > 1 ? argv[1] : "127.0.0.1";
    int porta = argc > 2 ? atoi(argv[2]) : 5000;

    // Criar elementos do pipeline
    GstElement *pipeline = gst_pipeline_new("pipeline");
    // Vídeo antes de dividir
    GstElement *fonteVideo = gst_element_factory_make("videotestsrc", "fonteVideo");
    GstElement *conversaoVideo = gst_element_factory_make("videoconvert", "convVideo");
    GstElement *divisor = gst_element_factory_make("tee", "divisor");
    // Ramo 1 do tee: tela
    GstElement *filaTela = gst_element_factory_make("queue", "filaTela");
    GstElement *saidaTela = gst_element_factory_make("autovideosink", "saidaTela");
    // Ramo 2 do tee: rede
    GstElement *filaRede = gst_element_factory_make("queue", "filaRede");
    GstElement *x264 = gst_element_factory_make("x264enc", "x264");
    GstElement *parseVideo = gst_element_factory_make("h264parse", "parseVideo");
    // Ramo do áudio
    GstElement *fonteAudio = gst_element_factory_make("audiotestsrc", "fonteAudio");
    GstElement *conversaoAudio = gst_element_factory_make("audioconvert", "convAudio");
    GstElement *resample = gst_element_factory_make("audioresample", "resample");
    GstElement *aac = gst_element_factory_make("avenc_aac", "aac");
    GstElement *parseAudio = gst_element_factory_make("aacparse", "parseAudio");
    // Junta vídeo e áudio e envia
    GstElement *mux = gst_element_factory_make("mpegtsmux", "mux");
    GstElement *udp = gst_element_factory_make("udpsink", "udp");

    // Checar se algum veio null
    if (!pipeline || !fonteVideo || !conversaoVideo || !divisor || !filaTela || !saidaTela || !filaRede || !x264 || !parseVideo || !fonteAudio || !conversaoAudio || !resample || !aac || !parseAudio || !mux || !udp)
    {
        g_printerr("Erro ao criar elementos do pipeline.\n");
        return 1;
    }

    // Configurar os elementos da pipeline
    g_object_set(fonteVideo, "is-live", TRUE, NULL);
    gst_util_set_object_arg(G_OBJECT(fonteVideo), "pattern", "ball");
    g_object_set(x264, "bitrate", 500, "key-int-max", 30, NULL);
    gst_util_set_object_arg(G_OBJECT(x264), "tune", "zerolatency");
    gst_util_set_object_arg(G_OBJECT(x264), "speed-preset", "ultrafast");
    g_object_set(parseVideo, "config-interval", -1, NULL);
    g_object_set(fonteAudio, "is-live", TRUE, "freq", 440.0, "volume", 0.3, NULL);
    g_object_set(mux, "alignment", 7, NULL);
    g_object_set(udp, "host", host, "port", porta, "sync", FALSE, NULL);

    // Adicionar elementos ao pipeline
    gst_bin_add_many(GST_BIN(pipeline), fonteVideo, conversaoVideo, divisor, filaTela, saidaTela, filaRede, x264, parseVideo, fonteAudio, conversaoAudio, resample, aac, parseAudio, mux, udp, NULL);

    // Linkar elementos do pipeline: o tee liga em DOIS ramos (cada link pede uma saída nova do tee)
    if (!gst_element_link_many(fonteVideo, conversaoVideo, divisor, NULL) ||
        !gst_element_link_many(divisor, filaTela, saidaTela, NULL) ||
        !gst_element_link_many(divisor, filaRede, x264, parseVideo, mux, NULL) ||
        !gst_element_link_many(fonteAudio, conversaoAudio, resample, aac, parseAudio, mux, NULL) ||
        !gst_element_link(mux, udp))
    {
        // Se não conseguir linkar, printa erro e libera memória
        g_printerr("Erro ao linkar elementos do pipeline.\n");
        gst_object_unref(pipeline);
        return 1;
    }

    // Iniciar o pipeline
    gst_element_set_state(pipeline, GST_STATE_PLAYING);
    g_print("Exibindo o video na tela e transmitindo video e audio para %s:%d (Ctrl+C para sair)\n", host, porta);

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
