#include <stdio.h>
#include <stdlib.h>
#include "chatgpt.h"


int main(void)
{

	const char *api_key = getenv("OPENAI_API_KEY");
	if (!api_key)
	{
		fprintf(stderr, "Error - No OPENAI_API_KEY is set.\n");
		fprintf(stderr, "Please set your env var API key before running.\n");
		return 1;
	}

	const char *prompt ="how u goin mate?";

	char *reply = chatgpt_query(api_key, prompt);

	if (reply)
	{
		printf("ChatGPT says: %s\n ", reply);
		free(reply);
	}
	else
	{
		fprintf(stderr, "Failed to get response.\n");
	}


	return 0;
}
