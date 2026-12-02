#include <gst/gst.h>
#include <stdlib.h>

// Treino 2 cria e executa uma pipeline que gera um tom de áudio e o transmite via UDP para um host e porta especificados.
int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);

    // Frequência do tom (vem do argumento do comando), padrão 400 Hz
    double freq = argc > 1 ? atof(argv[1]) : 400;
    const gchar *host = argc > 2 ? argv[2] : "127.0.0.1";
    int porta = argc > 3 ? atoi(argv[3]) : 5000;

    // Criar elementos do pipeline
    GstElement *pipeline = gst_pipeline_new("pipeline");
    GstElement *audioFonte = gst_element_factory_make("audiotestsrc", "fonte");
    GstElement *conversaoUsada = gst_element_factory_make("audioconvert", "conv");
    GstElement *aduioResample = gst_element_factory_make("audioresample", "resample");
    GstElement *filtro = gst_element_factory_make("capsfilter", "filtro");
    GstElement *rtpPay = gst_element_factory_make("rtpL16pay", "rtpPay");
    GstElement *sincronizacao = gst_element_factory_make("udpsink", "sinq");

    // Checar se algum veio null
    if (!pipeline || !audioFonte || !conversaoUsada || !aduioResample || !filtro || !rtpPay || !sincronizacao)
    {
        g_printerr("Erro ao criar elementos do pipeline.\n");
        return -1;
    }

    // Configurar os elementos da pipeline
    g_object_set(audioFonte, "is-live", TRUE, "freq", freq, NULL);
    g_object_set(filtro, "caps", gst_caps_from_string("audio/x-raw,format=S16BE,rate=44100, channels=2"), NULL);
    g_object_set(rtpPay, "pt", 96, NULL);
    g_object_set(sincronizacao, "host", host, "port", porta, NULL);

    // Adicionar elementos ao pipeline
    gst_bin_add_many(GST_BIN(pipeline), audioFonte, conversaoUsada, sincronizacao, NULL);

    // Linkar elementos do pipeline
    if (!gst_element_link_many(audioFonte, conversaoUsada, sincronizacao, NULL))
    {
        // Se não conseguir linkar, printa erro e libera memória
        g_printerr("Erro ao linkar elementos do pipeline.\n");
        gst_object_unref(pipeline);
        return -1;
    }

    // Iniciar o pipeline
    gst_element_set_state(pipeline, GST_STATE_PLAYING);
    g_print("Transmitindo %g Hz para %s:%d\n", freq, host, porta);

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
    gst_caps_unref(gst_caps_from_string("audio/x-raw,format=S16BE,rate=44100, channels=2"));

    return codigo;
};