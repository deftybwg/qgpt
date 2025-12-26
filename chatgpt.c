#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <curl/curl.h>
#include "cJSON.h"
#include "chatgpt.h"

/* memory for receiving the http response */
struct memory
{
	char *response;
	size_t size;
};

static size_t write_callback(void *contents, size_t size, size_t nmemb, void *userp)
{
	size_t total_size = size * nmemb;
	struct memory *mem = (struct memory *) userp;

	char *ptr = realloc(mem->response, mem->size + total_size + 1);
	if (!ptr) return 0;

	mem->response = ptr;
	memcpy(&(mem->response[mem->size]), contents, total_size);
	mem->size += total_size;
	mem->response[mem->size] = 0;

	return total_size;

}



char *chatgpt_query(const char *api_key, const char *prompt)





/* Building JSON object */

{
	cJSON *root = cJSON_CreateObject();

	cJSON_AddStringToObject(root, "model", "gpt-5");

	cJSON *messages = cJSON_CreateArray();
	cJSON *msg = cJSON_CreateObject();
	cJSON_AddStringToObject(msg, "role", "user");	
	cJSON_AddStringToObject(msg, "content", prompt);
	cJSON_AddItemToArray(messages, msg);
	cJSON_AddItemToObject(root, "messages", messages);

/* Get the string of this JSON object */
	char *json_data = cJSON_PrintUnformatted(root);
	cJSON_Delete(root);
	if (!json_data) return NULL;

/* using the libcurl library */
	CURL *curl;
	CURLcode res;
	struct curl_slist *headers = NULL;
	struct memory chunk = {0};

	curl_global_init(CURL_GLOBAL_ALL);	
	curl = curl_easy_init();
	if (!curl)
	{
		free(json_data);
		return NULL;
	}


/* making the curl request */	
	char auth_header[512];
	snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", api_key);

	headers = curl_slist_append(headers, auth_header);
	headers = curl_slist_append(headers, "Content-Type: application/json");
	

	curl_easy_setopt(curl, CURLOPT_URL, "https://api.openai.com/v1/chat/completions");
	curl_easy_setopt(curl, CURLOPT_POSTFIELDS, json_data);
	curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
	
	curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);	
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);
	

	res = curl_easy_perform(curl);

	curl_slist_free_all(headers);
	curl_easy_cleanup(curl);
	curl_global_cleanup();
	
	free(json_data);

/* handling the response data */
	if (res != CURLE_OK)
	{
		free(chunk.response);
		return NULL;
	}

	//printf("Response: \n\n\n%s\n\n\n", chunk.response);

/* now we just want to return the Content from the response JSON body */
	cJSON *resp_json = cJSON_Parse(chunk.response);
	if(!resp_json)
	{
		free(chunk.response);
		return NULL;
	}

	cJSON *choices = cJSON_GetObjectItem(resp_json, "choices");
	if(!cJSON_IsArray(choices) || cJSON_GetArraySize(choices) == 0)
	{
		cJSON_Delete(resp_json);
		free(chunk.response);
		return NULL;
	}

	cJSON *first_choice = cJSON_GetArrayItem(choices, 0);
	cJSON *message = cJSON_GetObjectItem(first_choice, "message");
	cJSON *content = cJSON_GetObjectItem(message, "content");
	
	if (!cJSON_IsString(content))
	{
		cJSON_Delete(resp_json);
		free(chunk.response);
		return NULL;
	}

/* handle openai-side errors */

	cJSON *error_obj = cJSON_GetObjectItem(resp_json, "error");
	if (error_obj)
	{
		cJSON *error_message = cJSON_GetObjectItem(error_obj, "message");

		if (error_message && cJSON_IsString(error_message))
		{
		 	fprintf(stderr, "API Error: %s\n", error_message->valuestring);
		}
		else
		{
			fprintf(stderr, "API returned an error, but no message.\n");
		}

		cJSON_Delete(resp_json);
		free(chunk.response);
		return NULL;
	}


	char *result = strdup(content->valuestring);

	cJSON_Delete(resp_json);
	free(chunk.response);
	return result;



}
