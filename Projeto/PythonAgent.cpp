#include "PythonAgent.h"
#include <cstdio>
#include <string>

using namespace std;

PythonAgent::PythonAgent(const string& key, const string& pyPath, const string& script) {
    apiKey = key;
    pythonPath = pyPath;
    scriptPath = script;
}

string PythonAgent::executeCommand(const string& command) {
    char buffer[4096];
    string result = "";
    
    // Redirecionar stderr para evitar logs
    string fullCommand = command + " 2>nul";
    
    FILE* pipe = _popen(fullCommand.c_str(), "r");
    if (!pipe) {
        return "{\"status\":\"error\",\"response\":\"Erro ao executar comando Python\"}";
    }
    
    while (fgets(buffer, sizeof(buffer), pipe) != NULL) {
        result += buffer;
    }
    
    _pclose(pipe);
    
    // comentario de teste 
    // Procurar por JSON válido
    size_t jsonStart = result.find("{");
    size_t jsonEnd = result.rfind("}");
    
    if (jsonStart != string::npos && jsonEnd != string::npos && jsonEnd > jsonStart) {
        result = result.substr(jsonStart, jsonEnd - jsonStart + 1);
    } else {
        return "{\"status\":\"error\",\"response\":\"Python nao retornou JSON valido\"}";
    }
    
    return result;
}

string PythonAgent::escapeString(const string& str) {
    string escaped = "";
    for (size_t i = 0; i < str.length(); i++) {
        char c = str[i];
        if (c == '"') {
            escaped += "\\\"";
        } else if (c == '\\') {
            escaped += "\\\\";
        } else {
            escaped += c;
        }
    }
    return escaped;
}

string PythonAgent::sendMessage(const string& message) {
    string escapedMsg = escapeString(message);
    string command = pythonPath + " " + scriptPath + 
                    " \"" + apiKey + "\" send \"" + escapedMsg + "\"";
    return executeCommand(command);
}

string PythonAgent::clearHistory() {
    string command = pythonPath + " " + scriptPath + 
                    " \"" + apiKey + "\" clear";
    return executeCommand(command);
}

string PythonAgent::extractResponse(const string& jsonOutput) {
    size_t start = jsonOutput.find("\"response\":\"");
    if (start == string::npos) {
        start = jsonOutput.find("\"response\": \"");
    }
    if (start == string::npos) {
        return "Erro: campo response nao encontrado no JSON";
    }
    
    start += 11; // Avançar após "\"response\":"
    if (jsonOutput[start] == ' ') start++; // Pular espaço se houver
    if (jsonOutput[start] != '"') {
        return "Erro: formato JSON invalido (esperado aspas)";
    }
    start++; // Pular a aspa de abertura
    
    size_t end = start;
    bool escaped = false;
    while (end < jsonOutput.length()) {
        if (jsonOutput[end] == '\\' && !escaped) {
            escaped = true;
        } else if (jsonOutput[end] == '"' && !escaped) {
            break;
        } else {
            escaped = false;
        }
        end++;
    }
    
    if (end >= jsonOutput.length()) {
        return "Erro: fim da resposta nao encontrado";
    }
    
    string response = jsonOutput.substr(start, end - start);
    
    // Processar sequências de escape
    string processed;
    for (size_t i = 0; i < response.length(); i++) {
        if (response[i] == '\\' && i + 1 < response.length()) {
            switch (response[i + 1]) {
                case 'n': processed += '\n'; i++; break;
                case 't': processed += '\t'; i++; break;
                case 'r': processed += '\r'; i++; break;
                case '\\': processed += '\\'; i++; break;
                case '"': processed += '"'; i++; break;
                default: processed += response[i]; break;
            }
        } else {
            processed += response[i];
        }
    }
    
    return processed;
}

bool PythonAgent::isError(const string& jsonOutput) {
    return jsonOutput.find("\"status\":\"error\"") != string::npos;
}