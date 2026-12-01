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