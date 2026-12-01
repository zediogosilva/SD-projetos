1.
Cremos que todas as funções implementadas estejam a funcionar corretamente. 
Tentámos reutilizar as funções dadas na melhor maneira que encontrámos. 
Conseguimos passar todos os testes fornecidos e testámos com o Valgrind os leaks de memória,
o que nos auxiliou a corrigir determinadas faltas na libertação de memória.


2.
Para testar o nosso código criámos os executáveis do client e do server como: ./binary/my_list_client ./binary/my_list_server

Em relação ao Protocol Buffers depois de compilado o .proto apenas fazemos clean do .pb-c.c
Deixámos o .pb-c.h sempre compilado para não aparecer erros no vscode quando este header era incluido em outras classes
Decidimos continuar a usar as nossas implementação do data e do list do projeto 1.

Quando testámos o nosso cliente com o servidor fornecido pelos professores deparámo-nos com problemas nos comandos:
 - get_by_year <ano>;
 - get_list_ordered_by_year;
No forum vimos que outros grupos estavam com o mesmo problema e que chegaram a conclusão 
que o server recebia OPCODES das mensagens diferentes das referenciadas no enunciado. 

Portanto fizemos da seguinte maneira:

COMANDO UTILIZADOR              MENSAGEM DE PEDIDO                  MENSAGEM DE RESPOSTA
add <data>                      OP_ADD CT_DATA <data>               OP_ADD+1 CT_NONE

get_by_marca <marca>            OP_GET CT_MARCA <marca>             OP_GET+1 CT_RESULT <value>

get_by_year <year>              OP_GETLISTBYTEAR CT_YEAR <year>     OP_GETLISTBYTEAR+1 CT_YEAR <cars>

get_model_list                  OP_GETMODELS CT_NONE                OP_GETMODELS+1 CT_MODEL <model>

get_list_ordered_by_year        OP_ORDER CT_NONE                    OP_ORDER+1 CT_LIST <cars>

remove <model>                  OP_DEL CT_MODEL <model>             OP_DEL+1 CT_NONE

size                            OP_SIZE CT_NONE                     OP_SIZE+1 CT_RESULT <size>

Segundo o enunciado trocámos:
- o CT_VALUE por CT_RESULT na operação get_by_marca porque não existe CT_VALUE no enumerado criado pelo Protocol Buffers;
- o OP_GET por OP_GETLISTBYTEAR na operação get_by_year para não existirem dois OP_GET em duas operações diferentes;
- o OP_GETLISTBYTEAR por OP_ORDER na operação get_list_ordered_by_year pela mesma razão de cima;

No geral, pensamos que esteja tudo a funcional em relação à interação Cliente-Servidor a quando testado pelas nossas
implementações my_list_client e my_list_server, porque em relação aos executáveis fornecidos para teste existem comandos
que não funcionam devido à diferença de OPCODES.

Fizemos alguns testes de memory leaks utilizando o Valgrind nas nossas classes e tratámos de eventuais fugas que apareceram.


3.
Pensamos que o objetivo desta fase foi cumprido. 

Criámos uma nova classe auxiliar.h/c onde colocámos as funções auxiliares de escrita no server.log, 
e a função para criar threads para cada cliente foi implementada no network_server.c.

No nosso server.log acrescentámos alguma informação para além do enunciado, nomeadamente sobre o pedido do cliente:
- Nos pedidos que têm argumentos como a MARCA e COMBUSTIVEL fizemos com que o nome, 
correspondente ao número (0, 1, 2, 3, 4) no pedido do cliente, também apareça no server.log.
- No caso do OPCODE_ADD tambem fizemos aparecer o preço.
- Decidímos acrescentar também o momento de abertura do servidor e o momento de fecho, para facilitar a leitura.

Em relação ao memory leaks tivemos de tratar de leaks do lado dos clientes nos casos em que estavamos a fazer 
free de uma estrutura data_t em vez de usar o data_destroy já implementado no projeto 1. 
    Casos estes como get_by_marca e get_by_year.
    Tratámos também de leaks anteriores do projeto 2 quando o cliente fechava abruptamente (Ctrl+C)

Em relação aos memory leaks da parte do servidor pensamos que estejam todos tratados.

    Usámos o pthread_join para que os clientes se mantenham ligados após o servidor começar o shutdown, 
desta maneira o servidor apenas encerra quando o último cliente desconectar-se do servidor.

NOTA: tal como no projeto 2 os executáveis do client e do server são: ./binary/my_list_client ./binary/my_list_server


4.
Corrigimos o nome da classe auxiliar.h/.c criada no projeto 3 para aux-private.h/.c.
Criámos 3 classes relacionadas ao zookeeper para melhor organização do nosso código.
    Temos a classe zk_generic-private que contém funções genéricas que usamos nas outras 2 classes.
    - A classe zk_chain-private trata das funções zookeeper que usámos no lado dos servidores.
    - A classe zk_clientview-private trata das funções zookeeper que usámos no lado dos clientes.

O zookeeper tem a configuração padrão, portanto apenas escuta o port 2181.
Para correr um servidor fazemos /binary/my_list_server: <IP:porto_zookeeper> <porto_servidor>
Para correr um cliente fazemos /binary/my_list-client: <IP:porto_zookeeper>

Acrescentámos um novo op_code, OP_SYNC, para tratar da sincronização entre dois servidores.
E OP_PROP, para tratar das propagações entre servidores.

No projeto 3 implementámos que o servidor após o shutdown apenas fechava se os clientes saíssem todos da sua ligação.
Nesta 4 fase do projeto, essa implementação não funciona pois se um servidor quiser sair tem de esperar 
que todos os clientes saem. 
Mas como não conseguimos implementar a 100% esta fase, não corrigimos essa implementação.
Portanto ao fechar os servidores na maioria dos casos é necessário sair com todos os clientes primeiro.

A maneira como fizemos a distinção de conexões entre clientes e servidores, causou que no server.log um cliente
seja conectado apenas quando faz a sua primeira leitura/escrita.

Não conseguimos organizar o código da maneira que queríamos.

Em relação aos memory leaks tivemos alguns em certas situaçõesque não conseguimos tratar.
