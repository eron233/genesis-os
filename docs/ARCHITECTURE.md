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

## Aplicativos de desktop

O núcleo portável inicial está em `desktop/core`, separado da compilação do kernel. RustWTM, rexplorer e WinRust são referências e fontes de módulos selecionados, não dependências de execução do Windows. VFS, IPC, compositor e serviços autorizados são pré-requisitos; ver [desktop](../desktop/README.md) para escopo, gates e proveniência. Nimbo permanece independente.

## Ponte experimental de diagnóstico

O formato GSD1 é uma fronteira de dados de diagnóstico versionada entre o demonstrador C de escalonamento e o consumidor Rust. Não é syscall, IPC, API de processos nem interface de produção. Cabeçalho de 16 bytes: magic ASCII GSD1, quantidade u16 LE, cursor u16 LE, sequência u64 LE; seguido por IDs u64 LE. Limite 64 IDs, tamanho exato, IDs não nulos/únicos, sequência não nula. A sequência é fornecida pelo chamador e o consumidor rejeita regressões. O produtor pressupõe exclusão de mutação concorrente e buffer de saída disjunto; nenhuma chamada de usuário está conectada.

Antes de ligar aplicativos a serviços reais: validar Rust e QEMU; consolidar memória e heap; estabelecer processos e isolamento, IPC e autorização; conectar VFS e métricas reais; só então substituir dados sintéticos do desktop. Não inventar métricas de CPU/RAM a partir do demonstrador.

## Planejador de páginas físicas (host-only)

O módulo C `memory_plan` normaliza uma janela alinhada de até 64 MiB (16.384 páginas de 4 KiB) em bitmap de 2 KiB. Marca somente páginas integralmente contidas em uma região utilizável; regiões reservadas têm precedência mesmo se ocupam um único byte. Sobreposições não duplicam a contagem. Não une fragmentos utilizáveis parciais, por conservadorismo. Não interpreta o mapa Multiboot diretamente e depende de uma lista completa de reservas fornecida pelo chamador. Não lê/escreve RAM física, não aloca, não zera páginas e não é uma autoridade de propriedade.

Próximo gate: inventário completo de regiões reservadas do carregador, kernel, firmware e dispositivos; conversão do mapa validado em intervalos; validação do plano no QEMU sem alocar páginas externas. Só então implementar propriedade e liberação de páginas, limpeza e sincronização. O módulo não é ligado à imagem de boot e não altera o alocador antigo.
