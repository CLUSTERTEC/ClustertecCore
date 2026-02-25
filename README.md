# ClustertecCore

## Visao geral

ClustertecCore e uma biblioteca compilada (binario pre-compilado + header) responsavel por gerenciar a comunicacao de um dispositivo IoT com a plataforma Clustertec. Internamente cuida gerencia o protocolo utilizado pela Clustertec, com publicacao periodica de telemetria, recepcao e aplicacao de configuracoes remotas, persistencia de estado em memoria retentiva e disparo de atualizacoes de firmware (OTA).

Por ser distribuida como binario, a biblioteca nao implementa nenhuma camada de transporte. Toda comunicacao com hardware, rede e armazenamento e feita por meio de ponteiros de funcao fornecidos pelo firmware integrador. A interface publica esta inteiramente descrita em `ClustertecCore.h`.


---

## Estrutura do repositorio

Cada processador possui sua propria pasta com o binario e o header correspondentes:

```
processorX/
├── CMakeLists.txt
├── include/
│   └── ClustertecCore.h
└── lib/
```


---

## Dependencias de funcao

Antes de chamar `Process()`, o firmware deve fornecer implementacoes para os seguintes grupos de funcionalidade, registrando cada uma conforme descrito na secao de callbacks:

- **Conexao MQTT/TLS** — conectar, desconectar, publicar, subscrever, verificar estado.
- **Requisicoes HTTPS** — GET e POST com suporte a cabecalhos customizados e corpo de resposta.
- **Memoria retentiva** — criar arquivo, escrever e ler com suporte a offset (SPIFFS, NVS ou equivalente).

A biblioteca chama essas funcoes de forma autonoma durante `Process()`. Se alguma nao estiver registrada quando for necessaria, o comportamento e indefinido.


---

## Criacao do objeto

```c
ClustertecSystemType *ClustertecSystemCreate(
    const char *Entity,
    unsigned  (* IsConnected)(void),
    int32_t   (* Publish)(char *Topic, char *Message),
    int32_t   (* WriteMemory)(char *FileName, uint8_t *Buffer, uint32_t BufferSize),
    int32_t   (* ReadMemory)(char *FileName,  uint8_t *Buffer, uint32_t BufferSize)
);
```

Aloca e inicializa o objeto principal. Retorna um ponteiro para `ClustertecSystemType` em caso de sucesso ou `NULL` em falha de alocacao.

| Parametro     | Descricao                                                                        |
|---------------|----------------------------------------------------------------------------------|
| `Entity`      | Nome da entidade registrada na plataforma Clustertec.        |
| `IsConnected` | Funcao de estado de conexao simplificada. Pode ser `NULL`.                       |
| `Publish`     | Funcao de publicacao simplificada. Pode ser `NULL`.                              |
| `WriteMemory` | Funcao de escrita simplificada. Pode ser `NULL`.                                 |
| `ReadMemory`  | Funcao de leitura simplificada. Pode ser `NULL`.                                 |

Na pratica, recomenda-se passar `NULL` para todos os callbacks e registra-los individualmente com as funcoes `Register*`, que aceitam as assinaturas completas descritas neste documento.

```c
ClustertecSystemType *Clustertec = ClustertecSystemCreate("NomeDaEntidade", NULL, NULL, NULL, NULL);
if (Clustertec == NULL) {
    /* tratar erro de alocacao */
}
```

A sequencia de inicializacao obrigatoria e:

```
1. ClustertecSystemCreate(...)          <- cria o objeto
2. Register*(...)                       <- registra todos os callbacks
3. Global / Diagnostic / InsertProduct  <- registra as variaveis
4. (loop) Process(epoch)                <- chamado periodicamente
```


---

## Registro de callbacks

Todos os metodos `Register*` retornam `ClustertecErrorEnum`. O valor `ClustertecOk` (0) indica sucesso. O registro deve ser feito antes da primeira chamada a `Process()`.

### Conexao MQTT

```c
ClustertecErrorEnum (* RegisterIsConnectionFunction)(unsigned (* IsConnected)(void));
```
Registra a funcao que informa se o cliente MQTT esta conectado ao broker. Deve retornar `1` quando conectado e `0` caso contrario.

```c
ClustertecErrorEnum (* RegisterIsConnectingFunction)(unsigned (* IsConnecting)(void));
```
Registra a funcao que informa se um handshake MQTT/TLS esta em andamento. Deve retornar `1` enquanto a conexao estiver sendo estabelecida.

```c
ClustertecErrorEnum (* RegisterConnectFunction)(
    int32_t (* Connect)(
        const char *ID,
        const char *WillTopic,
        const char *WillMessage,
        unsigned    AutoReconnect,
        const char *Endpoint,
        const char *Port,
        const char *RootCA,       uint32_t RootCALen,
        const char *Certificate,  uint32_t CertificateLen,
        const char *PrivateKey,   uint32_t PrivateKeyLen
    )
);
```
Registra a funcao de conexao ao broker MQTT com TLS mutuo. A biblioteca fornece os certificados em tempo de execucao — o firmware nao precisa armazena-los.

| Parametro        | Descricao                                                  |
|------------------|------------------------------------------------------------|
| `ID`             | Client ID unico do dispositivo.                            |
| `WillTopic`      | Topico do Last Will. Pode ser `NULL`.                      |
| `WillMessage`    | Mensagem do Last Will. Pode ser `NULL`.                    |
| `AutoReconnect`  | `1` para habilitar reconexao automatica.                   |
| `Endpoint`       | Endereco do broker (hostname ou IP).                       |
| `Port`           | Porta como string (ex.: `"8883"`).                        |
| `RootCA`         | Certificado da CA raiz em formato PEM.                     |
| `RootCALen`      | Tamanho de `RootCA` em bytes (incluindo terminador `\0`).  |
| `Certificate`    | Certificado do dispositivo em formato PEM.                 |
| `CertificateLen` | Tamanho de `Certificate` em bytes.                         |
| `PrivateKey`     | Chave privada do dispositivo em formato PEM.               |
| `PrivateKeyLen`  | Tamanho de `PrivateKey` em bytes.                          |

Retorno esperado da funcao registrada: `0` em sucesso, negativo em erro.

```c
ClustertecErrorEnum (* RegisterDisconnectFunction)(int32_t (* Disconnect)(void));
```
Registra a funcao de desconexao. Retorno esperado: `0` em sucesso.

```c
ClustertecErrorEnum (* RegisterPublishFunction)(
    int32_t (* Publish)(char *Topic, char *Message, int32_t MessageLen)
);
```
Registra a funcao de publicacao MQTT. `MessageLen < 0` indica que o tamanho deve ser obtido via `strlen`. Retorno esperado: `0` em sucesso, negativo em erro.

```c
ClustertecErrorEnum (* RegisterSubscribeFunction)(
    int32_t (* Subscribe)(
        const char *Topic,
        int32_t   (*Callback)(void *Arg, char *Message, uint32_t MessageLen),
        void      *CallbackArg
    )
);
```
Registra a funcao de subscricao. A biblioteca chama esse ponteiro para inscrever os topicos internos de controle. O firmware deve repassar as mensagens recebidas nesses topicos para o `Callback` correspondente.

#### Exemplo de registro MQTT

```c
/* Assinaturas das funcoes implementadas pelo firmware */
static int32_t  my_connect(const char *ID, const char *WillTopic,
                           const char *WillMessage, unsigned AutoReconnect,
                           const char *Endpoint, const char *Port,
                           const char *RootCA,      uint32_t RootCALen,
                           const char *Certificate, uint32_t CertificateLen,
                           const char *PrivateKey,  uint32_t PrivateKeyLen);
static int32_t  my_disconnect(void);
static unsigned my_is_connected(void);
static unsigned my_is_connecting(void);
static int32_t  my_publish(char *Topic, char *Message, int32_t MessageLen);
static int32_t  my_subscribe(const char *Topic,
                             int32_t (*Callback)(void *Arg, char *Message, uint32_t MessageLen),
                             void *CallbackArg);

/* Registro */
Clustertec->RegisterIsConnectionFunction(my_is_connected);
Clustertec->RegisterIsConnectingFunction(my_is_connecting);
Clustertec->RegisterConnectFunction(my_connect);
Clustertec->RegisterDisconnectFunction(my_disconnect);
Clustertec->RegisterPublishFunction(my_publish);
Clustertec->RegisterSubscribeFunction(my_subscribe);
```

### HTTPS

```c
ClustertecErrorEnum (* RegisterHttpsPostFunction)(
    int32_t (* HttpsPost)(
        void       *Arg,
        const char *Url,
        const char *Port,
        const char *AdditionalHeader,   uint32_t AdditionalHeaderSize,
        const char *Body,               uint32_t BodySize,
        char       *AnswerBody,         uint32_t *AnswerBodySize,
        char       *AnswerHeader,       uint32_t *AnswerHeaderSize
    ),
    void *FunctionArg
);
```

```c
ClustertecErrorEnum (* RegisterHttpsGetFunction)(
    int32_t (* HttpsGet)(
        void       *Arg,
        const char *Url,
        const char *Port,
        const char *AdditionalHeader,   uint32_t AdditionalHeaderSize,
        char       *AnswerBody,         uint32_t *AnswerBodySize,
        char       *AnswerHeader,       uint32_t *AnswerHeaderSize
    ),
    void *FunctionArg
);
```

`FunctionArg` e repassado como primeiro parametro (`Arg`) em cada chamada. Pode ser `NULL`.

`AdditionalHeader` deve estar no formato `"Key: Value\r\nKey2: Value2\r\n"`.

`AnswerBodySize` e `AnswerHeaderSize` sao parametros de entrada e saida: na entrada contem o tamanho do buffer disponivel; na saida contem o numero de bytes efetivamente escritos.

Retorno esperado: HTTP status code (ex.: `200`) em sucesso, negativo em erro de transporte.

**Body do POST:** a biblioteca envia requisicoes POST com o corpo no formato JSON. Quando nao ha dados adicionais, o corpo e um vetor JSON vazio:

```json
[]
```

A implementacao de `HttpsPost` deve estar preparada para receber e encaminhar esse conteudo sem modificacao. O `Content-Type` da requisicao deve ser `application/json`.

#### Exemplo de registro HTTPS

```c
static int32_t my_https_post(void *Arg,
                             const char *Url,  const char *Port,
                             const char *AdditionalHeader, uint32_t AdditionalHeaderSize,
                             const char *Body, uint32_t BodySize,
                             char *AnswerBody,   uint32_t *AnswerBodySize,
                             char *AnswerHeader, uint32_t *AnswerHeaderSize);

static int32_t my_https_get(void *Arg,
                            const char *Url,  const char *Port,
                            const char *AdditionalHeader, uint32_t AdditionalHeaderSize,
                            char *AnswerBody,   uint32_t *AnswerBodySize,
                            char *AnswerHeader, uint32_t *AnswerHeaderSize);

Clustertec->RegisterHttpsPostFunction(my_https_post, NULL);
Clustertec->RegisterHttpsGetFunction(my_https_get,   NULL);
```

### Memoria retentiva

```c
ClustertecErrorEnum (* RegisterCreateFileFunction)(
    int32_t (* CreateFile)(char *FileName, uint32_t MaxSize)
);
```
Registra a funcao que cria (ou verifica) um arquivo de tamanho fixo. Se o arquivo ja existir com o tamanho correto, a funcao pode nao fazer nada. Retorno esperado: `0` em sucesso.

```c
ClustertecErrorEnum (* RegisterWriteMemoryFunction)(
    int32_t (* WriteMemory)(char *FileName, uint8_t *Buffer,
                            uint32_t Offset, uint32_t BufferSize)
);
```
Registra a funcao de escrita com offset. `Offset` e a posicao inicial em bytes dentro do arquivo. Retorno esperado: `0` em sucesso.

```c
ClustertecErrorEnum (* RegisterReadMemoryFunction)(
    int32_t (* ReadMemory)(char *FileName, uint8_t *Buffer,
                           uint32_t Offset, uint32_t BufferSize)
);
```
Registra a funcao de leitura com offset. Retorno esperado: `0` em sucesso.

#### Exemplo de registro de memoria retentiva

```c
static int32_t my_create_file(char *FileName, uint32_t MaxSize);
static int32_t my_write(char *FileName, uint8_t *Buffer,
                        uint32_t Offset, uint32_t BufferSize);
static int32_t my_read(char *FileName,  uint8_t *Buffer,
                       uint32_t Offset, uint32_t BufferSize);

Clustertec->RegisterCreateFileFunction(my_create_file);
Clustertec->RegisterWriteMemoryFunction(my_write);
Clustertec->RegisterReadMemoryFunction(my_read);
```

---

## Registro de variaveis

A biblioteca opera sobre cinco categorias de variaveis. Todas sao registradas como ponteiros: a biblioteca le o valor no endereco informado a cada vez que monta o payload. O firmware e responsavel por manter os valores atualizados.

### Categorias

| Categoria      | Funcao                                   | Prefixo no payload | Descricao                              |
|----------------|------------------------------------------|--------------------|----------------------------------------|
| Global         | `Clustertec->Global`                     | `IDT_*`            | Identificacao do dispositivo           |
| Diagnostic     | `Clustertec->Diagnostic`                 | `DDT_*`            | Diagnostico em tempo de execucao       |
| Product        | `Clustertec->InsertProduct`              | `PDT_*`            | Telemetria especifica do produto       |
| ProductConfig  | `Clustertec->InsertProductConfig`        | —                  | Configuracao especifica do produto     |
| ProductCoeff   | `Clustertec->InsertProductCoefficients`  | —                  | Coeficientes de calibracao do produto  |

### Assinatura comum

Todos os metodos de registro compartilham o mesmo prototipo:

```c
ClustertecErrorEnum (* RegistroDeVariavel)(
    const char               *Key,
    void                     *Value,
    void                     *Arg,
    ClustertecVariableTypeEnum Type,
    ClustertecConfigTypeEnum   Config
);
```

| Parametro | Descricao                                                                                             |
|-----------|-------------------------------------------------------------------------------------------------------|
| `Key`     | Identificador da variavel na plataforma (ex.: `"IDT_FW"`, `"PDT_TEMP"`).                            |
| `Value`   | Ponteiro para a variavel C que contem o valor.                                                        |
| `Arg`     | Para `ClustertecTypeString`: ponteiro para o tamanho do buffer, cast para `void *` (ex.: `(void *)sizeof(buf)`). Para tipos numericos: `NULL`. |
| `Type`    | Tipo da variavel. Ver tabela de tipos.                                                                |
| `Config`  | Permissao de leitura/escrita na plataforma. Ver tabela de permissoes.                                 |

### Exemplo completo

O bloco abaixo ilustra os quatro casos de uso mais comuns: variavel de produto leitura-only, variavel global string leitura-only, variavel global numerica gravavel e variavel global string gravavel.

```c
/* ------------------------------------------------------------------
 * Declaracao das variaveis — devem ser estaticas ou globais,
 * pois a biblioteca mantem o ponteiro durante toda a execucao.
 * ------------------------------------------------------------------ */

/* Variaveis de produto (PDT_*) — leitura pela plataforma, escrita pelo firmware */
static float    pdt_temperature = 0.0f;  /* temperatura ambiente (C)   */
static float    pdt_humidity    = 0.0f;  /* umidade relativa (%)        */
static uint32_t pdt_co2         = 0;     /* CO2 equivalente (ppm)       */
static uint16_t pdt_tvoc        = 0;     /* compostos organicos (ppb)   */
static uint8_t  pdt_charging    = 0;     /* booleano: esta carregando?  */

/* Variaveis globais de identificacao (IDT_*) — somente leitura */
static char     g_fw_version[16]   = "1.0.0";
static char     g_board_model[32]  = "08309001";
static char     g_serial_ns[32]    = "2600000";
static uint32_t g_on_time          = 0;

/* Variaveis globais editaveis remotamente pela plataforma */
static char     g_alias[32]        = "MeuDispositivo"; /* pode ser renomeado na plataforma */
static uint32_t g_interval         = 60;               /* intervalo de postagem em segundos */

/* ------------------------------------------------------------------
 * Registro das variaveis de produto
 * InsertProduct — somente leitura pela plataforma, escrita pelo firmware
 * ------------------------------------------------------------------ */
Clustertec->InsertProduct("PDT_TEMP",  &pdt_temperature, NULL, ClustertecTypeFloat,  ClustertecConfigReadOnly);
Clustertec->InsertProduct("PDT_HUM",   &pdt_humidity,    NULL, ClustertecTypeFloat,  ClustertecConfigReadOnly);
Clustertec->InsertProduct("PDT_CO2",   &pdt_co2,         NULL, ClustertecTypeUint32, ClustertecConfigReadOnly);
Clustertec->InsertProduct("PDT_TVOC",  &pdt_tvoc,        NULL, ClustertecTypeUint16, ClustertecConfigReadOnly);
Clustertec->InsertProduct("PDT_CHRG",  &pdt_charging,    NULL, ClustertecTypeBool8,  ClustertecConfigReadOnly);

/* ------------------------------------------------------------------
 * Registro das variaveis globais de identificacao
 * Global com ClustertecConfigReadOnly — visivel na plataforma,
 * nao pode ser alterada remotamente.
 *
 * Para strings: Arg deve ser (void *)sizeof(buffer) para que
 * a biblioteca saiba o tamanho maximo do campo.
 * Para numericos: Arg deve ser NULL.
 * ------------------------------------------------------------------ */
Clustertec->Global("IDT_FW",         g_fw_version,  (void *)sizeof(g_fw_version),  ClustertecTypeString, ClustertecConfigReadOnly);
Clustertec->Global("IDT_BOARD_MODEL",g_board_model, (void *)sizeof(g_board_model), ClustertecTypeString, ClustertecConfigReadOnly);
Clustertec->Global("IDT_NS_IOT",     g_serial_ns,   (void *)sizeof(g_serial_ns),   ClustertecTypeString, ClustertecConfigReadOnly);
Clustertec->Global("IDT_ON_TIME",    &g_on_time,    NULL,                           ClustertecTypeUint32, ClustertecConfigReadOnly);

/* ------------------------------------------------------------------
 * Registro das variaveis globais editaveis
 * ClustertecConfigWritable — a plataforma pode alterar o valor
 * remotamente. O firmware deve verificar SaveConfiguration() e
 * persistir o novo valor quando solicitado.
 * ------------------------------------------------------------------ */
Clustertec->Global("IDT_ALIAS",    g_alias,     (void *)sizeof(g_alias), ClustertecTypeString, ClustertecConfigWritable);
Clustertec->Global("IDT_INTERVAL", &g_interval, NULL,                    ClustertecTypeUint32, ClustertecConfigWritable);
```

Apos o registro, o firmware atualiza os valores das variaveis antes de cada chamada a `Process()`. A biblioteca le os ponteiros originais, portanto basta atribuir o novo valor a variavel C:

```c
/* atualizar antes de Process() */
pdt_temperature = sensor_read_temp();
pdt_humidity    = sensor_read_hum();
g_on_time       = get_uptime_seconds();
```

---

## Tipos de variavel (ClustertecVariableTypeEnum)

| Constante              | Valor  | Descricao                              |
|------------------------|--------|----------------------------------------|
| `ClustertecTypeUint8`  | `0x10` | Inteiro nao sinalizado de 8 bits       |
| `ClustertecTypeInt8`   | `0x11` | Inteiro sinalizado de 8 bits           |
| `ClustertecTypeHex8`   | `0x18` | Hexadecimal de 8 bits                  |
| `ClustertecTypeBool8`  | `0x14` | Booleano em campo de 8 bits            |
| `ClustertecTypeUint16` | `0x20` | Inteiro nao sinalizado de 16 bits      |
| `ClustertecTypeInt16`  | `0x21` | Inteiro sinalizado de 16 bits          |
| `ClustertecTypeHex16`  | `0x28` | Hexadecimal de 16 bits                 |
| `ClustertecTypeBool16` | `0x24` | Booleano em campo de 16 bits           |
| `ClustertecTypeUint32` | `0x30` | Inteiro nao sinalizado de 32 bits      |
| `ClustertecTypeInt32`  | `0x31` | Inteiro sinalizado de 32 bits          |
| `ClustertecTypeHex32`  | `0x38` | Hexadecimal de 32 bits                 |
| `ClustertecTypeBool32` | `0x34` | Booleano em campo de 32 bits           |
| `ClustertecTypeFloat`  | `0x33` | Ponto flutuante de 32 bits (float)     |
| `ClustertecTypeUint64` | `0x40` | Inteiro nao sinalizado de 64 bits      |
| `ClustertecTypeInt64`  | `0x41` | Inteiro sinalizado de 64 bits          |
| `ClustertecTypeDouble` | `0x43` | Ponto flutuante de 64 bits (double)    |
| `ClustertecTypeString` | `0x50` | Cadeia de caracteres (nul-terminated)  |
| `ClustertecTypeArray`  | `0x80` | Vetor                                  |

---

## Permissoes de configuracao (ClustertecConfigTypeEnum)

| Constante                     | Descricao                                       |
|-------------------------------|-------------------------------------------------|
| `ClustertecConfigNo`          | Variavel nao aparece no arquivo de configuracao |
| `ClustertecConfigReadOnly`    | Visivel, somente leitura                        |
| `ClustertecConfigWritable`    | Visivel e gravavel pela plataforma              |
| `ClustertecConfigShow`        | Exibida na interface, sem permissao de escrita  |

---

## Variaveis esperadas pela plataforma

A plataforma Clustertec espera que as chaves abaixo estejam presentes e registradas nas categorias corretas. Variaveis ausentes sao ignoradas, mas podem causar comportamento incorreto no painel de controle.

### Identificacao do dispositivo (Global / IDT_*)

| Chave              | Tipo                  | Permissao                 | Descricao                        |
|--------------------|-----------------------|---------------------------|----------------------------------|
| `IDT_NS_IOT`       | `ClustertecTypeString`| `ClustertecConfigReadOnly`| Numero de serie da placa         |
| `IDT_MAC`          | `ClustertecTypeString`| `ClustertecConfigReadOnly`| Ultimos 3 bytes do MAC           |
| `IDT_BOARD_REV`    | `ClustertecTypeString`| `ClustertecConfigReadOnly`| Revisao do hardware              |
| `IDT_BOARD_MODEL`  | `ClustertecTypeString`| `ClustertecConfigReadOnly`| Modelo da placa                  |
| `IDT_NS_PROD`      | `ClustertecTypeString`| `ClustertecConfigReadOnly`| Numero de serie do produto       |
| `IDT_ALIAS`        | `ClustertecTypeString`| `ClustertecConfigWritable`| Nome do equipamento (editavel)   |
| `IDT_FW`           | `ClustertecTypeString`| `ClustertecConfigReadOnly`| Versao do firmware               |
| `IDT_ON_TIME`      | `ClustertecTypeUint32`| `ClustertecConfigReadOnly`| Tempo ligado em segundos         |
| `IDT_INTERVAL`     | `ClustertecTypeUint32`| `ClustertecConfigWritable`| Intervalo de postagem em segundos|
| `IDT_SSID`         | `ClustertecTypeString`| `ClustertecConfigReadOnly`| SSID da rede Wi-Fi conectada     |

### Diagnostico (Diagnostic / DDT_*)

| Chave              | Tipo                   | Permissao                  | Descricao                          |
|--------------------|------------------------|----------------------------|-----------------------------------------|
| `DDT_HEAP`         | `ClustertecTypeUint32` | `ClustertecConfigReadOnly` | Heap livre (bytes)                      |
| `DDT_STATE`        | `ClustertecTypeUint32` | `ClustertecConfigReadOnly` | Estado do sistema                       |
| `DDT_BOOT_REASON`  | `ClustertecTypeUint32` | `ClustertecConfigReadOnly` | Causa do ultimo reset                   |
| `DDT_BOOT_PARAM`   | `ClustertecTypeHex32`  | `ClustertecConfigReadOnly` | Parametro adicional de boot             |
| `DDT_RSSI`         | `ClustertecTypeInt32`  | `ClustertecConfigReadOnly` | Nivel de sinal Wi-Fi (dBm)              |
| `DDT_IP`           | `ClustertecTypeString` | `ClustertecConfigReadOnly` | Endereco IP do dispositivo              |
| `DDT_SUPPLY`       | `ClustertecTypeFloat`  | `ClustertecConfigReadOnly` | Tensao de alimentacao (V)               |
| `DDT_TEMP`         | `ClustertecTypeFloat`  | `ClustertecConfigReadOnly` | Temperatura interna da placa (graus C)  |

Os valores de diagnostico devem ser atualizados pelo firmware imediatamente antes de cada chamada a `Process()`.

---

## Loop principal

```c
ClustertecErrorEnum (* Process)(uint32_t ActualTime);
```

Executa o ciclo interno da biblioteca: verifica o estado da conexao, publica telemetria quando o intervalo configurado expirar, processa mensagens recebidas via MQTT e gerencia OTA. Deve ser chamada periodicamente com intervalo de ate 100 ms.

`ActualTime` e o tempo UNIX em segundos. Se o SNTP ainda nao sincronizou, pode-se passar `0` temporariamente.

Padrao recomendado de uso:

```c
while (1) {
    /* 1. Atualizar variaveis DDT_* */
    g_heap    = get_free_heap();
    g_on_time = get_uptime_seconds();

    /* 2. Atualizar variaveis PDT_* com leituras de sensores */
    sensors_read(&pdt_temp, &pdt_hum);

    /* 3. Chamar o processador da biblioteca */
    Clustertec->Process(get_unix_epoch());

    task_delay_ms(100);
}
```

---

## Funcoes do objeto

### ForcePostData / ForcePostConfig

```c
void (* ForcePostData)(void);
void (* ForcePostConfig)(void);
```

Forcam o envio imediato de dados de telemetria ou do arquivo de configuracao, independentemente do intervalo configurado.

---

### Atualizacao de firmware (OTA)

```c
unsigned (* NeedUpdate)(void);
char *   (* GetUpdateLink)(void);
```

`NeedUpdate()` retorna valor diferente de zero quando a plataforma sinalizou uma nova versao de firmware disponivel. `GetUpdateLink()` retorna a URL do arquivo `.bin`. O firmware e responsavel por executar o download e aplicar a atualizacao.

```c
if (Clustertec->NeedUpdate()) {
    const char *url = Clustertec->GetUpdateLink();
    ota_start(url);
}
```

### Reset remoto

```c
unsigned (* NeedReset)(void);
```

Retorna valor diferente de zero quando a plataforma solicitou um reset do dispositivo. O firmware e responsavel por executar o reset ao detectar esse estado.

```c
if (Clustertec->NeedReset()) {
    /* executar reset do sistema */
}
```

---

### TurboAquisition

```c
unsigned (* TurboAquisition)(void);
```

Indica que a plataforma solicitou aquisicao em alta frequencia. O firmware pode reduzir o intervalo de leitura de sensores enquanto essa flag estiver ativa.

---

### SaveConfiguration

```c
unsigned (* SaveConfiguration)(void);
```

Indica que ha configuracoes novas recebidas da plataforma aguardando persistencia. O firmware deve salvar o estado de todas as variaveis `ClustertecConfigWritable` quando essa flag retornar valor diferente de zero.

---

### Destruir objeto

```c
void (* Destroy)(void **System);
```

Libera toda a memoria alocada pelo objeto e anula o ponteiro. Use apenas ao encerrar o sistema deliberadamente.

```c
Clustertec->Destroy((void **)&Clustertec);
```

---

## Codigos de retorno (ClustertecErrorEnum)

| Constante                       | Valor | Descricao                                       |
|---------------------------------|-------|-------------------------------------------------|
| `ClustertecOk`                  |  0    | Sem erros                                       |
| `ClustertecWrongObject`         | -1    | Ponteiro de objeto invalido                     |
| `ClustertecCannotCreateItem`    | -2    | Falha ao alocar item interno                    |
| `ClustertecCannotCreateKey`     | -3    | Falha ao criar a chave                          |
| `ClustertecKeyNull`             | -4    | Parametro Key e nulo                            |
| `ClustertecValueNull`           | -5    | Parametro Value e nulo                          |
| `ClustertecInvalidType`         | -6    | Tipo de variavel invalido                       |
| `ClustertecWrongType`           | -7    | Tipo incompativel com a operacao                |
| `ClustertecWrongArg`            | -8    | Argumento incorreto                             |
| `ClustertecParam1Null`          | -9    | Primeiro parametro e nulo                       |
| `ClustertecInvalidAlarmOperation`| -10  | Operacao de alarme invalida                     |
| `ClustertecIDNull`              | -11   | Identificacao nula                              |
| `ClustertecCannotCreateID`      | -12   | Falha ao criar identificacao                    |
| `ClustertecProductStructNull`   | -13   | Estrutura de produto nula                       |
| `ClustertecProductKeyNotExist`  | -14   | Chave de produto nao encontrada                 |
| `ClustertecOperationNull`       | -15   | Operacao nula                                   |
| `ClustertecParam2Null`          | -16   | Segundo parametro e nulo                        |
| `ClustertecIDAlreadyExist`      | -17   | Identificacao ja registrada                     |
| `ClustertecAlarmNotExist`       | -18   | Alarme nao existe                               |
| `ClustertecMaxAlarmsReach`      | -19   | Limite maximo de alarmes atingido               |
| `ClustertecNotNeedUpdateAlarm`  | -20   | Alarme nao requer atualizacao                   |

---

## Checklist de integracao

- [ ] Chamar `ClustertecSystemCreate` com o nome correto da entidade antes de qualquer outro metodo.
- [ ] Registrar todos os callbacks MQTT: `RegisterIsConnectionFunction`, `RegisterIsConnectingFunction`, `RegisterConnectFunction`, `RegisterDisconnectFunction`, `RegisterPublishFunction`, `RegisterSubscribeFunction`.
- [ ] Registrar os callbacks HTTPS: `RegisterHttpsPostFunction`, `RegisterHttpsGetFunction`.
- [ ] Registrar os callbacks de memoria: `RegisterCreateFileFunction`, `RegisterWriteMemoryFunction`, `RegisterReadMemoryFunction`.
- [ ] Registrar todas as variaveis `IDT_*` via `Global` com os valores corretos de hardware.
- [ ] Registrar todas as variaveis `DDT_*` via `Diagnostic`.
- [ ] Registrar as variaveis de produto `PDT_*` via `InsertProduct`.
- [ ] Garantir que a memoria retentiva esteja inicializada e disponivel antes de `ClustertecSystemCreate`.
- [ ] Garantir que a conectividade de rede esteja inicializada antes de `ClustertecSystemCreate`.
- [ ] Atualizar os valores das variaveis `DDT_*` e `PDT_*` antes de cada chamada a `Process()`.
- [ ] Passar o epoch UNIX correto para `Process()` apos sincronizacao de tempo.
- [ ] Verificar `NeedUpdate()` e `NeedReset()` no loop se OTA e reset remoto forem utilizados.
- [ ] Verificar `SaveConfiguration()` no loop e persistir as variaveis `ClustertecConfigWritable` quando solicitado.
