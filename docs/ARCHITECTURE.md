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


## Incorporação seletiva das melhores arquiteturas de sistemas operacionais (requisito aprovado em 2026-12-25)

Objetivo: sistema independente Rust-first, seguro, responsivo e compatível, com prioridade para máquinas antigas. Incorporar soluções comprovadas, não misturar kernels completos nem multiplicar subsistemas concorrentes. Preservar a estratégia de boot e os gates existentes.

### Referências e decisões de engenharia

| Referência | Capacidade a incorporar ou avaliar |
| --- | --- |
| [Redox OS](https://github.com/redox-os/redox) | Separação de privilégios, serviços e drivers reiniciáveis em userspace, IPC com interfaces pequenas e versionadas; avaliar RedoxFS sem assumir adoção. |
| [Asterinas](https://asterinas.github.io/book/kernel/the-framekernel-architecture.html) | Confinar unsafe a uma base auditável de abstrações de hardware/memória; avaliar OSTD e compatibilidade Linux ABI, sem importar o framekernel integralmente. |
| [Maestro](https://github.com/maestro-os/maestro) | Minimalismo de kernel e implementação incremental de syscalls Linux; usar perfis de hardware para não excluir suporte legado necessário. |
| [Theseus](https://github.com/theseus-os/Theseus) | Propriedade de recursos pelo sistema de tipos, componentes reiniciáveis, recuperação e evolução de serviços; atualização de kernel a quente somente se demonstrada segura. |
| [Linux](https://github.com/torvalds/linux) | Escalonamento e prioridades, memória virtual, page cache, reclaim, compressão de memória sob pressão (zram como referência), PSI, I/O assíncrona, rede e cobertura de drivers. |
| [FreeBSD](https://github.com/freebsd/freebsd-src) | Pilha de rede, isolamento por capacidades, observabilidade e organização coerente do sistema base. |
| [NixOS](https://nixos.org/guides/how-nix-works/) e [OSTree](https://github.com/ostreedev/ostree) | Gerações reproduzíveis, armazenamento endereçado por conteúdo, atualizações atômicas e diferenciais, boot de recuperação e rollback; dados pessoais separados do sistema. |
| [Wine](https://gitlab.winehq.org/wine/wine) e [DXVK](https://github.com/doitsujin/dxvk) | Compatibilidade Windows em userspace, isolada e opcional; tradução de Direct3D suportada conforme GPU, fallback gráfico e requisitos de dependências. |
| [aria2](https://github.com/aria2/aria2) e [apt-fast](https://github.com/ilikenwf/apt-fast) | Motor de transferência conforme requisito anterior, sem duplicar serviço. |
| [uutils](https://github.com/uutils/coreutils), [ripgrep](https://github.com/BurntSushi/ripgrep), [Tantivy](https://github.com/quickwit-oss/tantivy), [Zstandard](https://github.com/facebook/zstd), [Rustic](https://github.com/rustic-rs/rustic) | Avaliar utilitários nativos, pesquisa e indexação incremental, compressão, backup deduplicado; todos sob limites de recursos. |

### Arquitetura alvo e restrições

- Kernel Rust no_std, mínimo e com interfaces seguras; unsafe restrito, documentado e auditado. Serviços com isolamento de endereço real quando necessário. Abstrações de tipos não substituem contenção por hardware de falhas de drivers. IPC eficiente com filas limitadas, controle de fluxo, buffers compartilhados autorizados e medição de cópias/context switches. DMA protegido por IOMMU quando disponível; restringir dispositivos de risco quando ausente.
- Escalonamento preemptivo, prioridades interativas, limites CPU/RAM/I/O/rede por serviço e aplicação; pressão de memória aciona reclaim e compressão conforme benefício medido. Serviços sob demanda, sem polling indiscriminado, adaptação térmica e energética sem desabilitar proteções.
- Hardware inicial x86-64, BIOS legado e UEFI conforme gates; inventário de CPUID e recursos, baseline sem exigir AVX, aceleração opcional por runtime dispatch. Avaliar x86 de 32 bits separadamente (não prometer suporte universal a PCs 2005–2010). Drivers virtuais antes dos físicos; matriz prioriza armazenamento SATA/AHCI/IDE quando necessário, USB, entrada, gráficos, áudio e rede. Fallback gráfico por CPU com orçamento de recursos.
- Armazenamento: VFS, consistência após perda de energia, flush/barreiras, recuperação testada, suporte a TRIM onde disponível; comparar sistemas de arquivos antes de escolher. Atualizações assinadas, transacionais, gerações com garbage collection, reversão autorizada sem reintroduzir versões revogadas; backups de dados separados de snapshots.
- Compatibilidade: ABI Linux incremental com testes por syscall/semântica; não confundir ABI de aplicações com ABI de drivers. Windows via camada em userspace (Wine/DXVK como referências/candidatos), não prometer compatibilidade geral, drivers Windows ou anti-cheat. Dependências não Rust permitidas apenas quando justificadas, auditadas e isoladas; Rust-first para implementação própria.
- Desktop, Nimbo, gerenciador de arquivos, tarefas, busca e demais utilitários integrados como processos fora do kernel; permissões explícitas de arquivos, rede, câmera, microfone e credenciais; firewall e cofre local; nenhuma telemetria sem consentimento, nenhum anúncio obrigatório.
- Reuso: por componente verificar licença, dependências, compatibilidade de distribuição e proveniência antes de copiar código; registrar versão/commit upstream, SBOM, avisos e obrigações, testes e custo de manutenção. Preferir reuso permitido de qualidade a reescrita indiscriminada; não contornar licenças. Projetos citados são referências, não dependências já incorporadas.

### Sequência de implementação e gates

1. Boot/kernel, exceções, memória física/virtual, isolamento de processos, timers, scheduler, IPC; QEMU e hardware de referência.
2. Drivers essenciais, VFS/armazenamento, rede, serviços supervisionados e limites de recursos; teste de falhas e recuperação.
3. Gerenciador de pacotes, motor de downloads, assinatura, atualização/rollback e recuperação de boot; teste de queda de energia/interrupção, corrupção e assinatura inválida.
4. Desktop nativo e aplicativos, perfis adaptativos, gráficos e acessibilidade; medir responsividade em hardware antigo.
5. Compatibilidade Linux e Windows incremental e opcional; matriz de aplicações reais e comparação com ambientes de referência.
6. Otimização baseada em perfil e auditoria final. Benchmarks comparativos em máquinas equivalentes com Windows e Linux, incluindo boot frio/quente, RAM residente e cache separadamente, CPU ociosa, latência p95/p99 de interação e IPC, throughput, consumo de energia, I/O, recuperação de falhas e instalação/atualização. Incluir cenário de 2 e 4 GB de RAM quando suportado. Metas exploratórias: desktop mínimo em até 256 MiB, desktop completo em até 512 MiB, CPU ociosa abaixo de 1% sob metodologia definida. Não declarar resultados ou superioridade sem medições reproduzíveis.

Estado: requisitos e referências aprovados; incorporação de código, implementação e benchmarks ainda pendentes. Não alterar o kernel existente nem promover à main até validação dos gates. A adoção de um kernel upstream integral, mudança de arquitetura ou escolha final de filesystem exige ADR comparativo e evidência; não assumir que as vantagens de arquiteturas diferentes se somam automaticamente.

## Engenharia de desempenho e escalonamento adaptativo (26/12/2026)

**Estado:** diretriz de engenharia aprovada em 26/12/2026; implementação e ganhos ainda sujeitos a validação. Não alterar a stack ou os contratos existentes apenas para atender esta diretriz.

- Medir antes de otimizar: baseline versionado, hardware/ambiente, dataset, carga, build e configuração reproduzíveis; registrar CPU, memória, throughput e latência p50/p95/p99, além de métricas específicas do componente. Comparar cenários frio/quente e sob carga; distinguir metas de resultados.
- Concorrência não equivale a paralelismo: tarefas de I/O preferencialmente assíncronas e orientadas a eventos; trabalho de CPU em pools reutilizáveis e limitados, dimensionados por núcleos disponíveis, quotas, memória e perfil de carga. Usar filas limitadas, backpressure, cancelamento, deadlines e orçamento por tarefa; evitar polling, thread por requisição e oversubscription. Work stealing e afinidade somente quando medidos; preservar justiça e responsividade.
- Reduzir alocações, cópias e acessos à memória em hot paths: avaliar buffers reutilizáveis, arenas/pools limitados, zero-copy com ownership claro, layout favorável ao cache, processamento incremental e batching com limites. SIMD com detecção de recursos e fallback compatível; aceleração por hardware quando disponível e vantajosa.
- Avaliar LTO/PGO e configurações release quando suportados pelo toolchain; medir tamanho, tempo de build, desempenho e compatibilidade. Otimizações devem preservar correção, isolamento, segurança, privacidade e acessibilidade. Não introduzir dependências, unsafe ou complexidade sem evidência e revisão.
- Gate de aceitação: testes funcionais e concorrentes, carga/soak, pressão de recursos e falhas; comparar baseline e candidato com amostras suficientes e variabilidade explícita; documentar regressões e justificativas. Definir budgets por hot path a partir de dados e bloquear regressões relevantes segundo os limites do projeto. Não declarar melhoria sem evidência.

### Aplicação ao Gênesis

- Separar threads de hardware, threads do kernel e tarefas leves de userspace; contabilizar estados runnable/bloqueado, filas por CPU, trocas de contexto, migrações, despertares, pressão de memória e tempo de espera. Não maximizar a contagem de threads.
- Introduzir escalonador simples e verificável primeiro; evoluir prioridades interativas, preempção, balanceamento e afinidade apenas após isolamento, temporizadores, SMP e testes de starvation/inversão de prioridade. Serviços de fundo recebem budgets, sem impedir progresso. Agrupar temporizadores quando não comprometer deadlines.
- I/O, IPC e motor de downloads: event-driven, filas com quotas, buffers compartilhados apenas com ownership e isolamento, concorrência adaptativa a CPU/RAM/disco/rede. Nunca transferir políticas de userspace indiscriminadamente ao kernel.
- Perfil x86-64 conservador para hardware antigo elegível; detectar extensões em runtime (sem exigir AVX globalmente), fallback escalar e testes em 2/4 GiB quando suportados. Compatibilidade de hardware de 2005–2010 deve ser comprovada por modelo/ISA; máquinas exclusivamente 32-bit ficam fora do alvo x86-64 inicial.
- Gates específicos: latência de input sob carga, CPU ociosa/despertares, tempo de boot, memória residente, I/O, fairness e recuperação de pressão. Manter Rust-first, Assembly apenas onde necessário e os gates arquiteturais anteriores.
