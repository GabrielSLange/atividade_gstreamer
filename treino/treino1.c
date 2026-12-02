#include <gst/gst.h>
#include <stdlib.h>
// Treino 1 cria e executa uma pipeline simples que gera um tom de áudio e o reproduz localmente.
// A frequência do tom pode ser especificada como argumento do comando, caso contrário, será usada a frequência padrão de 5000 Hz.
int main(int argc, char *argv[])
{
	gst_init(&argc, &argv);

	// Frequência do tom (vem do argumento do comando), padrão 5000 Hz
	double freq = argc > 1 ? atof(argv[1]) : 5000;

	// Criar elementos do pipeline
	GstElement *pipeline = gst_pipeline_new("pipeline");						   // Nome do pipeline
	GstElement *audioFonte = gst_element_factory_make("audiotestsrc", "fonte");	   // Nome do elemento
	GstElement *conversaoUsada = gst_element_factory_make("audioconvert", "conv"); // Nome do elemento
	GstElement *sincronizacao = gst_element_factory_make("autoaudiosink", "sinq"); // Nome do elemento

	// Checar se algum veio null
	if (!pipeline || !audioFonte || !conversaoUsada || !sincronizacao)
	{
		g_printerr("Erro ao criar elementos do pipeline.\n");
		return -1;
	}

	// Configurar a frequência do tom
	g_object_set(audioFonte, "freq", freq, NULL);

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
	g_print("Pipeline iniciado.\n");

	// Esperar até que o pipeline termine ou ocorra um erro
	GstBus *busao = gst_element_get_bus(pipeline);
	GstMessage *message = NULL;
	// Variável para armazenar o código de retorno
	int codigo = 0;

	message = gst_bus_timed_pop_filtered(busao, 5 * GST_SECOND, GST_MESSAGE_ERROR | GST_MESSAGE_EOS);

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