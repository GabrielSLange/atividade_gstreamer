#include <gst/gst.h>
#include <stdlib.h>

// Treino 4 cria e executa uma pipeline que toca um vídeo e um áudio de arquivos ao mesmo tempo, mudando o FPS, o tamanho e a cor do vídeo.
// Uso: treino4 [fps] [largura] [altura]   (padrão: 5 160 90)
// Rode a partir da raiz do projeto: os arquivos estão em treino/video.mp4 e treino/audio.ogg.
// Aqui a pipeline é escrita como um texto, igual ao gst-launch, e o gst_parse_launch cria e liga os elementos sozinho.
int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);

    // Argumentos passados no comando
    int fps = argc > 1 ? atoi(argv[1]) : 5;
    int largura = argc > 2 ? atoi(argv[2]) : 160;
    int altura = argc > 3 ? atoi(argv[3]) : 90;

    // Montar o texto da pipeline (os %d são trocados pelos valores acima)
    gchar *texto = g_strdup_printf(
        // Vídeo: o filesrc lê o arquivo e o decodebin decodifica
        "filesrc location=treino/video.mp4 ! decodebin ! "
        "videoconvert ! "
        "videorate ! video/x-raw,framerate=%d/1 ! "      // muda os quadros por segundo
        "videoscale ! video/x-raw,width=%d,height=%d ! " // muda o tamanho
        "videoconvert ! video/x-raw,format=GRAY8 ! "     // colorido -> cinza
        "videoconvert ! autovideosink "                  // mostra na tela
        // Áudio: o mesmo caminho, com o arquivo de áudio
        "filesrc location=treino/audio.ogg ! decodebin ! "
        "audioconvert ! audioresample ! autoaudiosink", // toca no alto-falante
        fps, largura, altura);

    // Criar a pipeline a partir do texto
    GError *erro = NULL;
    GstElement *pipeline = gst_parse_launch(texto, &erro);
    g_free(texto);
    if (erro != NULL)
    {
        g_printerr("Erro ao criar a pipeline: %s\n", erro->message);
        g_error_free(erro);
        return 1;
    }

    // Iniciar o pipeline
    gst_element_set_state(pipeline, GST_STATE_PLAYING);
    g_print("Reproduzindo video.mp4 e audio.ogg (%d FPS, %dx%d, cinza)\n", fps, largura, altura);

    // Esperar até que o pipeline termine (fim do arquivo) ou ocorra um erro
    GstBus *busao = gst_element_get_bus(pipeline);
    GstMessage *message = gst_bus_timed_pop_filtered(busao, GST_CLOCK_TIME_NONE, GST_MESSAGE_ERROR | GST_MESSAGE_EOS);

    // Variável para armazenar o código de retorno
    int codigo = 0;

    if (message && GST_MESSAGE_TYPE(message) == GST_MESSAGE_ERROR)
    {
        gst_message_parse_error(message, &erro, NULL);
        g_printerr("Erro no pipeline: %s\n", erro->message);
        g_error_free(erro);
        codigo = 1;
    }
    else
    {
        g_print("Fim do arquivo.\n");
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
