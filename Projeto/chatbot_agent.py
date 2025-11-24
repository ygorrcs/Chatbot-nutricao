#!/usr/bin/env python3
# -*- coding: utf-8 -*-
import sys
import json
import os
import warnings
import re

# SUPRIMIR TODOS OS LOGS
os.environ['GRPC_VERBOSITY'] = 'ERROR'
os.environ['GLOG_minloglevel'] = '3'
os.environ['PYTHONWARNINGS'] = 'ignore'
os.environ['TF_CPP_MIN_LOG_LEVEL'] = '3'

warnings.filterwarnings('ignore')

# Fechar stderr antes de importar bibliotecas
sys.stderr = open(os.devnull, 'w')

try:
    import google.generativeai as genai
except ImportError:
    sys.stderr = sys.__stderr__
    output = {
        "status": "error",
        "response": "Biblioteca nao instalada. Execute: pip install google-generativeai"
    }
    print(json.dumps(output, ensure_ascii=False))
    sys.exit(1)

def sanitize_text(text):
    """Substitui caracteres Unicode problemáticos por equivalentes ASCII"""
    replacements = {
        '\u221a': 'sqrt',
        '\u00b2': '^2',
        '\u00b3': '^3',
        '\u00b0': ' graus',
        '\u00d7': 'x',
        '\u00f7': '/',
        '\u2260': '!=',
        '\u2264': '<=',
        '\u2265': '>=',
        '\u221e': 'infinito',
        '\u03c0': 'pi',
        '\u03b8': 'theta',
        '\u03b1': 'alpha',
        '\u03b2': 'beta',
        '\u03b3': 'gamma',
        '\u2192': '->',
        '\u2190': '<-',
        '\u2192': '=>',
        '\u2200': 'para todo',
        '\u2203': 'existe',
        '\u2208': 'pertence',
        '\u2209': 'nao pertence',
        '\u222b': 'integral',
        '\u2207': 'nabla',
        '\u2211': 'somatorio',
    }
    
    for unicode_char, replacement in replacements.items():
        text = text.replace(unicode_char, replacement)
    
    text = re.sub(r'[^\x00-\x7F\u00C0-\u00FF\u0100-\u017F]', ' ', text)
    
    return text

def parse_conversation(payload):
    """Converte o JSON recebido do C++ em componentes utilizáveis pelo Gemini."""
    try:
        entries = json.loads(payload)
    except json.JSONDecodeError as exc:
        raise ValueError(f"JSON invalido: {str(exc)}")
    
    if not isinstance(entries, list):
        raise ValueError("JSON deve ser uma lista de mensagens")
    
    system_instruction = None
    conversation = []
    
    for entry in entries:
        if not isinstance(entry, dict):
            continue
        role = entry.get("role")
        content = entry.get("content", "")
        if not isinstance(content, str):
            content = str(content)
        
        if role == "system":
            system_instruction = content
            continue
        if role == "user":
            conversation.append(("user", content))
        elif role == "assistant":
            conversation.append(("assistant", content))
    
    if not conversation or conversation[-1][0] != "user":
        raise ValueError("A ultima mensagem deve ser uma pergunta do usuario")
    
    latest_user_message = conversation[-1][1]
    
    history = []
    for role, content in conversation[:-1]:
        if role == "user":
            history.append({"role": "user", "parts": [{"text": content}]})
        elif role == "assistant":
            history.append({"role": "model", "parts": [{"text": content}]})
    
    return system_instruction, history, latest_user_message

class GeminiAgent:
    def __init__(self, api_key):
        try:
            genai.configure(api_key=api_key)
            self.model_name = 'gemini-2.5-flash-lite'
        except Exception as e:
            raise Exception(f"Erro ao inicializar: {str(e)}")
    
    def _build_model(self, system_instruction):
        if system_instruction:
            return genai.GenerativeModel(self.model_name, system_instruction=system_instruction)
        return genai.GenerativeModel(self.model_name)
    
    def send_message(self, message):
        try:
            system_instruction, history, latest_question = parse_conversation(message)
            model = self._build_model(system_instruction)
            chat = model.start_chat(history=history)
            response = chat.send_message(latest_question)
            
            # Sanitizar a resposta antes de retornar
            sanitized_response = sanitize_text(response.text)
            
            return {
                "status": "success",
                "response": sanitized_response
            }
        except Exception as e:
            return {
                "status": "error", 
                "response": f"Erro ao enviar mensagem: {str(e)}"
            }
    
    def clear_history(self):
        return {
            "status": "success",
            "response": "Historico limpo com sucesso"
        }

def main():
    try:
        if len(sys.argv) < 3:
            output = {
                "status": "error",
                "response": "Argumentos insuficientes"
            }
            print(json.dumps(output, ensure_ascii=False))
            return
        
        api_key = sys.argv[1]
        command = sys.argv[2]
        
        agent = GeminiAgent(api_key)
        
        if command == "send":
            if len(sys.argv) < 4:
                output = {
                    "status": "error",
                    "response": "Mensagem nao fornecida"
                }
                print(json.dumps(output, ensure_ascii=False))
                return
            message = sys.argv[3]
            result = agent.send_message(message)
        elif command == "clear":
            result = agent.clear_history()
        else:
            result = {
                "status": "error",
                "response": f"Comando desconhecido: {command}"
            }
        
        print(json.dumps(result, ensure_ascii=False))
        sys.stdout.flush()
        
    except Exception as e:
        # Sanitizar também a mensagem de erro
        error_msg = sanitize_text(str(e))
        output = {
            "status": "error",
            "response": f"Erro critico: {error_msg}"
        }
        print(json.dumps(output, ensure_ascii=False))
        sys.stdout.flush()

if __name__ == "__main__":
    main()