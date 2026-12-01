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
