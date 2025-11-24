#include <iostream>
#include <string>
#include <cstdlib>
#include <vector>
#include <windows.h>
#include <locale.h>
#include "PythonAgent.h"

using namespace std;

// SUA CHAVE DE API AQUI - COLE SUA CHAVE ENTRE AS ASPAS
const string GEMINI_API_KEY = "AIzaSyBz0yoWBgJ8CUTo5t9a_x9f8ydRZq8I-AU";

const size_t MAX_MEMORY_MESSAGES = 10;

// Configurar console para UTF-8
void setupConsole() {
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    system("chcp 65001 > nul");
    
    // Tentar diferentes localidades
    setlocale(LC_ALL, "pt_BR.UTF-8");
    setlocale(LC_ALL, "Portuguese_Brazil.1252");
    setlocale(LC_ALL, "");
}

string escapeJson(const string& input) {
    string escaped;
    escaped.reserve(input.length());
    for (size_t i = 0; i < input.length(); ++i) {
        char c = input[i];
        switch (c) {
            case '\"': escaped += "\\\""; break;
            case '\\': escaped += "\\\\"; break;
            case '\n': escaped += "\\n"; break;
            case '\r': escaped += "\\r"; break;
            case '\t': escaped += "\\t"; break;
            default: escaped += c; break;
        }
    }
    return escaped;
}

string buildHistoryJson(const vector<string>& entries) {
    string json = "[";
    for (size_t i = 0; i < entries.size(); ++i) {
        if (i > 0) {
            json += ",";
        }
        json += entries[i];
    }
    json += "]";
    return json;
}

void trimHistory(vector<string>& entries) {
    while (entries.size() > MAX_MEMORY_MESSAGES + 1) {
        entries.erase(entries.begin() + 1);
    }
}

int main() 
{
    setupConsole();
    
    PythonAgent agent(GEMINI_API_KEY, "python", "chatbot_agent.py");
    const string systemMessage = "{\"role\": \"system\", \"content\": \"Você é um tutor especializado em nutrição e estilo de vida saudável. Responda apenas a perguntas diretamente relacionadas a esses tópicos, rejeitando cordialmente outros assuntos. Utilize evidências científicas atualizadas, considere as capacidades do modelo Gemini e organize a resposta de forma clara, precisa e didática.\"}";
    vector<string> historyEntries;
    historyEntries.push_back(systemMessage);
	string pergunta;
	string resposta;

    cout << endl << "Ola! Sou um tutor focado em nutricao e estilo de vida saudavel. Vamos comecar?" << endl;
    cout << "  /limpar  - Limpar historico" << endl;
    cout << "  /sair    - Encerrar" << endl << endl;
    
    while (true) 
	{
		
        cout << "Voce: ";
        getline(cin, pergunta);
        
        if (pergunta == "/sair") 
		{
            cout << endl << "Encerrando chatbot. Ate logo!" << endl;
            break;
        }
        
        if (pergunta == "/limpar") 
        {
            historyEntries.clear();
            historyEntries.push_back(systemMessage);
            cout << "Historico interno limpo. Como posso ajudar agora?" << endl << endl;
            continue;
        }

		// Criando prompt
		historyEntries.push_back("{\"role\": \"user\", \"content\": \"" + escapeJson(pergunta) + "\"}");
        trimHistory(historyEntries);
        string historico = buildHistoryJson(historyEntries);
		
        cout << endl << "Processando..." << endl;
        string jsonResponse = agent.sendMessage(historico);
        resposta = agent.extractResponse(jsonResponse);
        cout << resposta << endl << endl;
        historyEntries.push_back("{\"role\": \"assistant\", \"content\": \"" + escapeJson(resposta) + "\"}");
        trimHistory(historyEntries);
        
    }
    
    return 0;
}