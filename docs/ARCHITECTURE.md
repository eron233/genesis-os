# Direção arquitetural do Gênesis

Sistema operacional independente, inicialmente x86-64.

- Boot: Assembly/C legado em ambiente Multiboot1 para validar o primeiro kernel; avaliar Limine/UEFI após o gate.
- Kernel principal futuro: Rust no_std, com limites de unsafe explícitos e verificáveis.
- Hardware: interfaces com escopo restrito. Não usar memória física como se fosse memória segura.
- Processos: isolamento de endereços com privilégios de CPU; syscalls, IPC e permissões mínimas.
- Drivers: virtualizados primeiro, físicos depois; mover serviços a userspace quando a base permitir.
- Desktop e Íris: processos opcionais fora do kernel, sem dependência de boot ou segredos embarcados.
- Metas de RAM e latência: comparar com Windows e Linux no mesmo hardware e tarefas equivalentes.
- Não declarar superioridade até benchmarks reproduzíveis.

## Motor nativo de downloads e pacotes (requisito aprovado)

Integrar um serviço de transferência nativo em Rust, em userspace isolado e com privilégios mínimos, compartilhado pelo gerenciador de pacotes, instalador, atualizador e aplicações autorizadas (incluindo Nimbo quando compatível). Referências: [aria2](https://github.com/aria2/aria2) como referência funcional principal de transferência paralela e segmentada; [apt-fast](https://github.com/ilikenwf/apt-fast) como referência de paralelismo de dependências. São referências de arquitetura, não dependências obrigatórias nem vencedores comprovados de desempenho.

- Resolver a árvore de dependências antes de enfileirar downloads; transferir pacotes independentes simultaneamente, respeitando limites de rede, memória, CPU, disco e servidor. Instalar em ordem de dependências, com verificação antes da ativação.
- Segmentar arquivos quando o servidor suportar requisições de intervalo; adaptar concorrência e tamanho dos segmentos; reutilizar conexões e aproveitar fontes autorizadas equivalentes com hashes verificados.
- Cache endereçado por conteúdo, deduplicação de downloads, atualizações diferenciais quando disponíveis, escrita incremental no disco, retomada persistente e recuperação de falhas com backoff.
- HTTPS, validação de certificados, metadados de repositório assinados, hashes de conteúdo, proteção contra rollback indevido; HTTP/2 e HTTP/3/QUIC conforme suporte da pilha de rede. Nunca executar pacotes não verificados.
- Fila compartilhada com prioridades, cancelamento, limites de recursos e isolamento de credenciais por aplicação; otimizar para hardware antigo e preservar responsividade sob carga.
- Critérios de aceitação: benchmarks reproduzíveis de tempo total, throughput, pico de RAM/CPU, uso de disco e latência sob carga; testes de interrupção, retomada, arquivos corrompidos, servidor sem suporte a intervalos e dependências conflitantes. Comparar com downloads sequenciais e aria2/apt-fast em condições equivalentes quando viável.

Estado: planejado, não implementado. Depende de rede, armazenamento persistente, isolamento de processos, IPC e infraestrutura de pacotes do Gênesis; não integrar transferências ao kernel nem promover à main sem os gates existentes.
