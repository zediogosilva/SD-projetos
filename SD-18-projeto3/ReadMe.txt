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