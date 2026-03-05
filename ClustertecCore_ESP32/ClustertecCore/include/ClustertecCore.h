#ifndef CLUSTERTECSYSTEM_H
#define CLUSTERTECSYSTEM_H

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Tipo de operação permitidas para alarmes e eventos
 * 
 */
typedef enum{
    ClustertecOperationEqual = 0, /*Variável com valor igual à referência*/
    ClustertecOperationDifferent, /*Variável com valor diferente da referência*/
    ClustertecOperationLess, /*Variável menor que a referência*/
    ClustertecOperationMore, /*Variável maior que a referência*/
    ClustertecOperationLessEqual, /*Variável menor ou igual à referência*/
    ClustertecOperationMoreEqual, /*Variável maior ou igual à referência*/
    ClustertecOperationInRange, /*Variável dentro da faixa de referência - em implementação*/
    ClustertecOperationOutRange, /*Variável fora da faixa de referência - em implementação */
    ClustertecOperationTrue, /*Variável é verdadeira (valor diferente de 0)*/
    ClustertecOperationFalse, /*Variável é falsa (valor igual à 0)*/
    ClustertecOperationNone,
}ClustertecAlarmOperationEnum;

/**
 * @brief Tipos de variáveis permitidas nas funções de inserção
 * 
 */
typedef enum{
    ClustertecTypeFunction = 0, /*Variável é um função*/
    ClustertecTypeBoolean = 0x1, /*Variável é booleana (1 bit)*/
    ClustertecTypeChar = 0x02, /*Variável é um char (8 bits)*/

    ClustertecType8 = 0x10, /*Variável é de 8 bits*/
    ClustertecTypeUint8 = 0x10, /*Variável é inteiro não sinalizado de 8 bits*/
    ClustertecTypeInt8 = 0x11, /*Variável é inteiro sinalizado de 8 bits*/
    ClustertecTypeHex8 = 0x18, /*Variável é hexadecimal de 8 bits*/
    ClustertecTypeBool8 = 0x14, /*Variável é booleana em um campo de 8 bits*/
    
    ClustertecType16 = 0x20, /*Variável é de 16 bits*/
    ClustertecTypeUint16 = 0x20, /*Variável é inteiro não sinalizado de 16 bits*/
    ClustertecTypeInt16 = 0x21, /*Variável é inteiro sinalizado de 16 bits*/
    ClustertecTypeHex16 = 0x28, /*Variável é hexadecimal de 16 bits*/
    ClustertecTypeBool16 = 0x24, /*Variável é booleana em um campo de 16 bits*/

    ClustertecType32 = 0x30, /*Variável é de 32 bits*/
    ClustertecTypeUint32 = 0x30, /*Variável é inteiro não sinalizado de 32 bits*/
    ClustertecTypeInt32 = 0x31, /*Variável é inteiro sinalizado de 32 bits*/
    ClustertecTypeHex32 = 0x38, /*Variável é hexadecimal de 32 bits*/
    ClustertecTypeBool32 = 0x34, /*Variável é booleana em um campo de 32 bits*/
    ClustertecTypeFloat = 0x33, /*Variável é float (real de 32 bits)*/

    ClustertecType64 = 0x40, /*Variável é de 64 bits*/
    ClustertecTypeUint64 = 0x40, /*Variável é inteiro não sinalizado de 64 bits*/
    ClustertecTypeInt64 = 0x41, /*Variável é inteiro sinalizado de 64 bits*/
    ClustertecTypeDouble = 0x43, /*Variável é double (real de 64 bits)*/
    
    ClustertecTypeString = 0x50, /*Variável é um texto*/

    ClustertecTypeArray = 0x80 /*Variável é um vetor*/
}ClustertecVariableTypeEnum;

/**
 * @brief Permissão de configuração para as variáveis
 * 
 */
typedef enum{
    ClustertecConfigNo = 0, /*Variável não é visível no arquivo de configuração*/
    ClustertecConfigReadOnly = 0x01, /*Variável é somente leitura*/
    ClustertecConfigWritable = 0x02, /*Variável é editável*/
    ClustertecConfigShow = 0x04, /*Variável é visível no arquivo de configuração*/
}ClustertecConfigTypeEnum;

/**
 * @brief Retornos das funções
 * 
 */
typedef enum{
    ClustertecNotNeedUpdateAlarm = -20, /*Alarme não precisa ser atualizado*/
    ClustertecMaxAlarmsReach = -19, /*Quantidade máxima de alarmes atingida*/
    ClustertecAlarmNotExist = -18, /*Alarme não existe*/
    ClustertecIDAlreadyExist = -17, /*Identificação do alarme já existe*/
    ClustertecParam2Null = -16, /*Parametro 2 é nulo*/
    ClustertecOperationNull = -15, /*Operação é nula*/
    ClustertecProductKeyNotExist = -14, /*CHave de produto não existe*/
    ClustertecProductStructNull = -13, /*Estrutura de produto é nula*/
    ClustertecCannotCreateID = -12, /*Não é possível criar a identificação*/
    ClustertecIDNull = -11, /*Identificação é nula*/
    ClustertecInvalidAlarmOperation = -10, /*Operação de alarme inválida*/
    ClustertecParam1Null = -9, /*Parametro 1 é nulo*/
    ClustertecWrongArg = -8, /*Argumento errado*/
    ClustertecWrongType = -7, /*Tipo errado*/
    ClustertecInvalidType = -6, /*Tipo inválido*/
    ClustertecValueNull = -5, /*Valor é nulo*/
    ClustertecKeyNull = -4, /*Chave é nula*/
    ClustertecCannotCreateKey = -3, /*Não é possível criar a chave*/
    ClustertecCannotCreateItem = -2, /*Não é possível criar o item*/
    ClustertecWrongObject = -1, /*Objeto errado*/
    ClustertecOk = 0, /*Sem erros*/
}ClustertecErrorEnum;

/**
 * @brief Estrutura do objeto Clustertec
 * 
 */
typedef struct{
    uint32_t :32;

    void (* Destroy)(void **System); /*Destroi estrutura e libera a memória*/
    ClustertecErrorEnum (* InsertProduct)(const char *Key, void *Value, void *Arg, ClustertecVariableTypeEnum Type, ClustertecConfigTypeEnum Config); /*Inserir variável na estrutura de produtos*/
    ClustertecErrorEnum (* InsertProductConfig)(const char *Key, void *Value, void *Arg, ClustertecVariableTypeEnum Type, ClustertecConfigTypeEnum Config); /*Inserir variável na estrutura de configuração do produto*/
    ClustertecErrorEnum (* InsertProductCoefficients)(const char *Key, void *Value, void *Arg, ClustertecVariableTypeEnum Type, ClustertecConfigTypeEnum Config); /*Inserir variável na estrutura de calibração do produto*/
    ClustertecErrorEnum (* Global)(const char *Key, void *Value, void *Arg, ClustertecVariableTypeEnum Type, ClustertecConfigTypeEnum Config); /*Inserir variável na estrutura de informações gerais*/
    ClustertecErrorEnum (* Diagnostic)(const char *Key, void *Value, void *Arg, ClustertecVariableTypeEnum Type, ClustertecConfigTypeEnum Config); /*Inserir variável na estrutura de diagnóstico*/
    ClustertecErrorEnum (* Process)(uint32_t ActualTime); /*Loop para processar as requisições. Deve ser chamado periodicamente*/
    ClustertecErrorEnum (* RegisterIsConnectionFunction)(unsigned (* IsConnected)(void)); /*Registrar função IsConnection - Sistema está conectado?*/
    ClustertecErrorEnum (* RegisterIsConnectingFunction)(unsigned (* IsConnecting)(void)); /*Registrar função IsConnecting - Sistema está conectando?*/
    ClustertecErrorEnum (* RegisterConnectFunction)(int32_t (* Connect)(const char * ID, const char *WillTopic, const char *WillMessage, unsigned AutoReconnect, const char *Endpoint, const char *Port, const char *RootCA, uint32_t RootCALen, const char *Certificate, uint32_t CertificateLen, const char *PrivateKey, uint32_t PrivateKeyLen)); /*Registrar função Connect - Conectar*/
    ClustertecErrorEnum (* RegisterDisconnectFunction)(int32_t (* Disconnect)(void)); /*Registrar função Disconnect - Desconectar*/
    ClustertecErrorEnum (* RegisterPublishFunction)(int32_t (* Publish)(char *Topic, char *Message, int32_t MessageLen)); /*Registrar função Publish - Publicar/Enviar mensagem*/
    ClustertecErrorEnum (* RegisterSubscribeFunction)(int32_t (* Subscribe)(const char *Topic, int32_t (*Callback)(void *Arg, char *Message, uint32_t MessageLen), void *CallbackArg)); /*Registrar função Subscrive - Inscrever/Ler mensagem*/
    ClustertecErrorEnum (* RegisterCreateFileFunction)(int32_t (* CreateFile)(char *FileName, uint32_t MaxSize)); /*Registrar função CreateFile - Criar arquivo na memória retentiva*/
    ClustertecErrorEnum (* RegisterWriteMemoryFunction)(int32_t (* WriteMemory)(char *FileName, uint8_t *Buffer, uint32_t Offset, uint32_t BufferSize)); /*Registrar função WriteMemory - Escrever na memória retentiva*/
    ClustertecErrorEnum (* RegisterReadMemoryFunction)(int32_t (* ReadMemory)(char *FileName, uint8_t *Buffer, uint32_t Offset, uint32_t BufferSize)); /*Registrar função ReadMemory - Ler da memória retentiva*/
    ClustertecErrorEnum (* EventCreate)(void * Variable, uint32_t Arg, ClustertecVariableTypeEnum Type, ClustertecAlarmOperationEnum Operation, const char *Message); /*Criar evento*/
    ClustertecErrorEnum (* RegisterSaveMemoryFunction)(void (* Callback)(void *This, char *Message), void *CallbackArg); /*Registrar função SaveMemory - Salvar na memória retentiva - DEPRECIADA*/
    ClustertecErrorEnum (* RegisterSyncVariable)(uint32_t *Sync); /*Registrar a variável Sync - Sincronização. Necessário para sincronizar a configuração*/
    ClustertecErrorEnum (* SetLongTimeMemorySize)(uint32_t MemorySizekB); /*Informa o tamanho de memória disponível para salvamento dos dados de memória*/
    ClustertecErrorEnum (* RegisterHttpsGetFunction)(int32_t (* HttpsGet)(void *Arg, const char *Url, const char *Port, const char *AdditionalHeader, uint32_t AdditionalHeaderSize, char *AnswerBody, uint32_t *AnswerBodySize, char *AnswerHeader, uint32_t *AnswerHeaderSize), void *FunctionArg);
    ClustertecErrorEnum (* RegisterHttpsPostFunction)(int32_t (* HttpsPost)(void *Arg, const char *Url, const char *Port, const char *AdditionalHeader, uint32_t AdditionalHeaderSize, const char *Body, uint32_t BodySize, char *AnswerBody, uint32_t *AnswerBodySize, char *AnswerHeader, uint32_t *AnswerHeaderSize), void *FunctionArg);

    void * (*RpcProcess)(char *Arg, void *lAnswer); /*Chama a função de processamento do jSON RPC*/
    void (* ForcePostData)(void); /*Forçar envio de mensagem*/
    void (* ForcePostConfig)(void); /*Forçar envio de configuração*/

    unsigned (* TurboAquisition)(void); /*Verifica se foi solicitada aquisição turbo*/
    unsigned (* SaveConfiguration)(void); /*Verifica se foi solicitado salvamento das configurações*/

    unsigned (* NeedUpdate)(void); /*Verifica se foi solicitada atualização do firmware*/
    char * (* GetUpdateLink)(void); /*Retorna o link com o arquivo para atualização do firmware*/

    unsigned (* NeedReset)(void); /*Verifica se foi solicitado resete*/
}ClustertecSystemType;

/**
 * @brief 
 * 
 */
typedef void(* ClustertecCustomFunction)(char *Message, void *Arg);

/**
 * @brief Função de criação do sistema da Clustertec
 * 
 * @param Entity - 
 * @param IsConnected 
 * @param Publish 
 * @param WriteMemory 
 * @param ReadMemory 
 * @return ClustertecSystemType* 
 */
ClustertecSystemType *ClustertecSystemCreate(const char *Entity, unsigned (* IsConnected)(void), int32_t (* Publish)(char *Topic, char *Message), int32_t (* WriteMemory)(char *FileName, uint8_t *Buffer, uint32_t BufferSize), int32_t (* ReadMemory)(char *FileName, uint8_t *Buffer, uint32_t BufferSize));

#ifdef __cplusplus
}
#endif

#endif //CLUSTERTECSYSTEM_H