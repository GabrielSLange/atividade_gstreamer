#include <gst/gst.h>
#include <stdlib.h>

// Treino 3 cria e executa uma pipeline que recebe um tom de áudio transmitido via RTP/UDP em uma porta, usando um jitter buffer, e o toca no alto-falante.
int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);

    // Argumentos passados no comando

    int porta = argc > 1 ? atoi(argv[1]) : 5000;
    int lantencia_ms = argc > 2 ? atoi(argv[2]) : 200;

    // Criar elementos do pipeline
    GstElement *pipeline = gst_pipeline_new("pipeline");
    GstElement *udpSrc = gst_element_factory_make("udpsrc", "udpSrc");
    GstElement *rtpJitter = gst_element_factory_make("rtpjitterbuffer", "jitter");
    GstElement *rtpDepay = gst_element_factory_make("rtpL16depay", "rtpDepay");
    GstElement *audioConvert = gst_element_factory_make("audioconvert", "conv");
    GstElement *audioResample = gst_element_factory_make("audioresample", "resample");
    GstElement *sincronizacao = gst_element_factory_make("autoaudiosink", "sinq");

    // Checar se algum veio null
    if (!pipeline || !udpSrc || !rtpJitter || !rtpDepay || !audioConvert || !audioResample || !sincronizacao)
    {
        g_printerr("Erro ao criar elementos do pipeline.\n");
        return -1;
    }

    // Configurar os elementos da pipeline
    g_object_set(udpSrc, "port", porta, "caps", gst_caps_from_string("application/x-rtp,media=audio,clock-rate=44100,encoding-name=L16,channels=2,payload=96"), NULL);
    g_object_set(rtpJitter, "latency", lantencia_ms, NULL);

    // Adicionar elementos ao pipeline
    gst_bin_add_many(GST_BIN(pipeline), udpSrc, rtpJitter, rtpDepay, audioConvert, audioResample, sincronizacao, NULL);

    // Linkar elementos do pipeline
    if (!gst_element_link_many(udpSrc, rtpJitter, rtpDepay, audioConvert, audioResample, sincronizacao, NULL))
    {
        // Se não conseguir linkar, printa erro e libera memória
        g_printerr("Erro ao linkar elementos do pipeline.\n");
        gst_object_unref(pipeline);
        return -1;
    }

    // Iniciar o pipeline
    gst_element_set_state(pipeline, GST_STATE_PLAYING);
    g_print("Recebendo na porta %d (jitter buffer: %d ms)\n", porta, lantencia_ms);

    // Esperar até que o pipeline termine ou ocorra um erro
    GstBus *busao = gst_element_get_bus(pipeline);
    GstMessage *message = NULL;
    // Variável para armazenar o código de retorno
    int codigo = 0;

    // Esperar indefinidamente até que o pipeline termine ou ocorra um erro
    message = gst_bus_timed_pop_filtered(busao, GST_CLOCK_TIME_NONE, GST_MESSAGE_ERROR | GST_MESSAGE_EOS);

    g_print("Pipeline finalizada ...\n");

    if (message && GST_MESSAGE_TYPE(message) == GST_MESSAGE_ERROR)
    {
        g_printerr("Erro no pipeline.\n");
        codigo = -1;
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
};