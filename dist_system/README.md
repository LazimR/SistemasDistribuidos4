# Sistema Distribuído em C++ - Mestre, Escravos e Cliente de Terminal

## Estrutura
- `master/`: servidor mestre
- `slave_palavras/`: escravo responsável por contar palavras totais e únicas
- `slave_tamanho/`: escravo responsável por encontrar a menor e a maior palavra
- `client_terminal/`: cliente em linha de comando
- `common/`: bibliotecas header-only (`cpp-httplib` e `nlohmann/json`)

## Arquitetura
- O **cliente** envia o arquivo `.txt` ao **mestre** via HTTP REST.
- O **mestre** consulta a saúde dos dois escravos em `/health`.
- Em seguida, o mestre dispara **duas execuções paralelas** para chamar:
  - `slave_palavras` em `/palavras`
  - `slave_tamanho` em `/tamanho`
- Quando recebe as duas respostas, o mestre consolida tudo e devolve um JSON ao cliente.

## Subida dos containers
```bash
docker compose up --build
```

Serviços expostos:
- Mestre: `http://localhost:8080`
- Escravo 1: `http://localhost:8081`
- Escravo 2: `http://localhost:8082`

## Endpoints do Mestre
- `GET /health`
- `POST /processar`
- `POST /analisar`

O mestre aceita:
1. **multipart/form-data** com os campos:
   - `arquivo`
   - `texto`
2. **JSON** com um dos campos:
```json
{ "text": "casa\ncarro\nbola\ncasa" }
```
ou
```json
{ "texto": "casa\ncarro\nbola\ncasa" }
```

## Cliente de terminal
### Compilar
```bash
cd client_terminal
make
```

### Executar
```bash
./client_terminal palavras.txt
```

Ou informando outra URL do mestre:
```bash
./client_terminal palavras.txt http://localhost:8080/processar
```

## Exemplo de arquivo `palavras.txt`
```txt
uva
banana
pera
uva
abacaxi
```

## Exemplo de resposta esperada
```json
{
  "status": "success",
  "resultado": {
    "total_palavras": 5,
    "palavras_unicas": 4,
    "palavra_mais_curta": "uva",
    "palavra_mais_longa": "abacaxi"
  }
}
```

## Teste com curl
### Enviando arquivo
```bash
curl -X POST http://localhost:8080/processar \
  -F "arquivo=@palavras.txt" \
  -F "texto=<palavras.txt"
```

### Enviando JSON
```bash
curl -X POST http://localhost:8080/processar \
  -H "Content-Type: application/json" \
  -d '{"text":"uva\nbanana\npera\nuva"}'
```
