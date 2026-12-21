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

## Adaptador de inventário Multiboot1 (host-only)

O módulo `memory_inventory` traduz um mapa binário Multiboot1 fornecido pelo chamador em intervalos para `memory_plan`. Aceita registros estendidos, limita o mapa a 8192 bytes e 128 registros, rejeita truncamento e overflow, ignora intervalos vazios e trata todos os tipos exceto 1 como reservados. Reserva conservadoramente o primeiro MiB e incorpora intervalos ocupados explícitos. Se faltar capacidade ou houver dados inválidos, não publica um plano parcial.

A lista adicional precisa incluir a imagem do kernel, pilha e tabelas de páginas (quando fora da imagem), toda a estrutura do carregador e suas referências, módulos, firmware e dispositivos. Não há inventário automático completo dessas referências; o adaptador não autoriza alocação. A janela ainda é de até 64 MiB e o módulo permanece fora do boot. Próximo passo: inventariar metadados e referências suportadas, rejeitar formatos não tratados, testar o plano em QEMU sem tocar memória externa.

## Reservas do carregador: subconjunto estrito (host-only)

O módulo `boot_reservations` recebe uma cópia contígua de bytes com base física declarada, nunca converte endereços físicos em ponteiros. Inventaria a imagem do kernel (alinhada a páginas), 116 bytes da estrutura Multiboot1, intervalo do mapa e strings opcionais de comando/nome do carregador, limitadas a 4096 bytes. Rejeita sobreposições e qualquer flag fora dos bits 0, 1, 2, 6 e 9; bit 6 é obrigatório. Limita o intervalo ao primeiro GiB e o mapa a 8192 bytes. O mapa precisa ser validado separadamente pelo adaptador de inventário. Não pressupõe que um boot GRUB real esteja no subconjunto suportado.

Módulos, tabelas de símbolos, drives, configuração, APM, VBE, framebuffer e outras referências ainda não são tratados; uma flag indicando qualquer deles interrompe a operação. A lista não comprova ausência de reservas de firmware/dispositivos. Próximo gate: ampliar o subconjunto e testar a composição com o mapa e com reservas explícitas; depois confirmar os metadados reais em QEMU, sem alocação. Não ligado ao boot.

## Ampliação das reservas e composição (host-only)

A etapa seguinte amplia o subconjunto de flags para incluir bit 3 (módulos). Até 16 módulos, tabela de descritores de 16 bytes, intervalos de payload e strings opcionais são reservados. Capacidade total de 38 intervalos. Payloads não são lidos; devem estar abaixo do primeiro GiB. Descritores e strings precisam estar presentes no snapshot; sobreposições e intervalos vazios de payload são rejeitados. A política ainda rejeita todos os outros bits não suportados.

A função genesis_boot_memory_plan usa exclusivamente o mapa referenciado pelo snapshot validado, reúne reservas explícitas adicionais e chama o inventário existente. Ainda é um cálculo host-only; a janela fica no primeiro GiB. Não é prova de inventário completo. Faltam símbolos, drives, APM, VBE, framebuffer e outras estruturas; não há acesso físico ou transferência de propriedade. Não ligar ao boot sem validar a coleta real e as reservas de firmware.

## Reservas de framebuffer (host-only)

O bit 12 do Multiboot1 agora é suportado para o inventário. O módulo framebuffer_reservation valida dimensões, pitch, profundidade, canais RGB sem sobreposição e paleta indexada; reconhece também texto EGA com 16 bits por caractere. O endereço de vídeo é u64 e pode exceder o primeiro GiB ou 4 GiB, pois não é dereferenciado. A extensão é calculada como pitch vezes altura com verificação de overflow. Paletas exigem intervalo presente no snapshot. O inventário aumenta para 40 intervalos, e a janela de planejamento continua limitada ao primeiro GiB. Não há driver nem mapeamento de vídeo. Campos VBE e demais flags não tratadas ainda causam rejeição. Referência: https://www.gnu.org/software/grub/manual/multiboot/multiboot.html (Multiboot1, boot information format).

## Concessões experimentais de páginas (host-only)

O módulo page_leases copia e valida um plano de páginas, usa bitmap de disponibilidade e até 256 concessões simultâneas de uma página de 4 KiB cada. A geração monotônica e o proprietário devem coincidir na liberação. A busca circular evita sempre começar na primeira página. O limite simultâneo é experimental (1 MiB de concessões), não a capacidade final de RAM. Os metadados ocupam cerca de 8 KiB em x86-64. Não há alocação contígua, sincronização, limpeza de páginas, mapeamento ou autenticação de donos. O chamador confiável deve serializar operações, evitar cópias concorrentes do plano, não reinicializar enquanto houver concessões e invalidar todos os identificadores antes de nova instância. Gerações não são credenciais nem garantias entre instâncias. O código não acessa RAM física e permanece fora da imagem do kernel.

Próximo gate: testar a cadeia plano -> concessões com reservas reais, revisar ciclo de vida/identidade, completar inventário do boot, validar QEMU em ambiente autorizado e estabelecer limpeza e sincronização antes de qualquer transferência de propriedade real.

## Identidade e teste integrado de concessões

A API genesis_page_leases_init agora exige epoch não nulo fornecido pelo chamador confiável. A concessão inclui endereço, proprietário, geração e epoch; a liberação exige coincidência dos quatro. O chamador deve garantir epoch nunca reutilizado e não inicializar sobre uma instância ativa; não há serviço de atribuição persistente de epochs. Não é autenticação nem isolamento. Metadados crescem para aproximadamente 10 KiB no x86-64, mantendo o limite de 256 concessões.

O teste integrado constrói um mapa sintético Multiboot com módulo, framebuffer, região reservada e reserva explícita: 55 de 64 páginas são elegíveis. Compara disponibilidade e concessões com um modelo independente a cada uma de 10.000 iterações determinísticas; verifica também rejeição de concessão da instância anterior com mesmo endereço, proprietário e geração. Próximo gate: limpeza de conteúdo em arena controlada, sincronização e validação de boot antes de permitir propriedade real.

## Arena controlada e limpeza de páginas (host-only)

A arena page_arena associa um buffer fornecido pelo chamador ao intervalo lógico do plano e reutiliza page_leases. O conteúdo de cada página concedida é zerado por escritas voláteis antes de retornar a concessão e novamente na liberação. Leitura e escrita verificam proprietário, epoch, geração e limites da página. Páginas reservadas não são tocadas. A operação de liberação atualiza o bitmap antes de limpar, portanto depende de serialização de todas as chamadas e ausência de acesso externo ao buffer; não usar em concorrência nem expor diretamente a estrutura. A arena, o backing buffer e buffers de E/S devem ser disjuntos. Não há garantia de limpeza de caches, isolamento por MMU, autenticação de proprietário ou acesso a RAM física. Não ligado ao boot.

Próximo gate: estabelecer sincronização do ciclo completo, revisar invalidação e isolamento real de mapeamentos e testar QEMU antes de usar memória externa à imagem.

## Sincronização experimental da arena (host-only)

O adaptador page_arena_sync usa uma trava atômica C11 com semântica acquire/release. Uma tentativa concorrente retorna BUSY sem alterar a arena ou os resultados; não há espera interna. A trava cobre todo o ciclo de concessão, leitura, escrita, limpeza e liberação, inclusive a janela entre disponibilização lógica e limpeza física do buffer controlado. Estatísticas são copiadas sob a mesma trava. O chamador deve inicializar antes de publicar, não reinicializar durante acesso e nunca contornar o adaptador ou acessar o buffer diretamente. O teste usa pthreads apenas no host. Não há garantia de justiça, latência, ausência de starvation, sincronização de interrupções ou suporte SMP no kernel. Nenhuma alteração no boot. Próximo gate: modelo de memória virtual e integração em ambiente de boot validado, incluindo invalidação de mapeamentos antes da reutilização.

## Modelo inicial de endereçamento virtual (host-only)

O módulo vm_model mantém até oito espaços e 128 mapeamentos totais de páginas individuais, usando arena controlada e concessões exclusivas. Identificadores monotônicos dentro de epoch fornecido pelo chamador. Endereços de usuário alinhados entre 64 KiB e 2^47 (limite superior exclusivo), permissões lógicas R/W/X com W^X, sem compartilhamento de páginas. O conteúdo inicial pode ser copiado antes de publicar um mapeamento. Destruição de espaço exige desmapeamento explícito de todas as páginas. Leituras e escritas são limitadas a uma página; desmapeamento reutiliza limpeza da arena. O chamador deve serializar todas as operações do modelo, não acessar diretamente a arena nem os buffers, não reinicializar instâncias ativas e fornecer epochs únicos. A fachada sincronizada anterior não é usada pelo modelo: proteger somente a arena não protegeria a tabela virtual. Não há tabelas de páginas reais, MMU, TLB, CR3, faults, execução de código, autenticação ou isolamento de hardware. Permissões são verificações de metadados, não proteção de CPU. Próximo gate: validar limites/capacidade e sincronização do modelo completo; preparar codificação auditável de tabelas sem ativá-las; validar QEMU antes de integrar ao boot.

## Sincronização do modelo de memória virtual (host-only)

A fachada vm_sync usa uma trava atômica única com acquire/release sobre a tabela de espaços, mapeamentos e arena. Todas as operações passam pelo mesmo gate; BUSY não executa a operação. A checagem de permissão isolada é informativa e pode ficar obsoleta; leitura e escrita revalidam sob a trava. As estatísticas são uma cópia coerente no instante da consulta. Inicializar antes de compartilhar, não reinicializar instâncias acessíveis, não copiar a estrutura, não contornar a fachada e manter buffers de E/S disjuntos. O chamador confiável deve atribuir epochs exclusivos e coordenar a vida útil de espaços; isso não é autenticação. Sem garantia de justiça, latência, SMP ou tratamento de interrupções. O teste concorrente usa pthreads apenas no host. O próximo gate é a representação auditável das tabelas de páginas x86-64 sem ativação, seguida de validação do boot e isolamento pela MMU.

### Cobertura adicional do ciclo de vida concorrente

O teste test_vm_lifecycle_sync cria e destrói um espaço a cada ciclo, além de mapear, ler, escrever e desmapear. Verifica W^X, identificadores encerrados, sentinelas externos, página reservada e disputa por um mapeamento. A fachada vm_sync permanece inalterada. A verificação de permissões em uma chamada isolada não reserva o mapeamento para chamadas posteriores; somente cada operação individual é serializada. Não há proteção real por MMU, integração com IRQ ou garantia de justiça.

## Codificação offline de entradas x86-64

paging_codec decompõe endereços de usuário de 64 KiB até 2^47 exclusivo nos quatro índices PML4/PDPT/PD/PT e deslocamento. Codifica folhas de 4 KiB e links de tabelas, com largura física configurável de 32 a 52 bits. Folhas aceitam R, RW ou RX; W+X e permissões sem R são rejeitadas (o modelo lógico anterior permite algumas permissões que não são representáveis diretamente). Decodificação aceita bits A/D, mas rejeita outros campos fora do subconjunto. Links intermediários permissivos são restritos pelas folhas e não devem ser usados para mapear o kernel. Assume RAM comum e NXE ativo; não detecta capacidades de CPU, não aceita páginas grandes, PAT, chaves de proteção ou criptografia de memória. Não constrói árvores nem ativa registradores. Referência: https://wiki.osdev.org/Paging e Intel SDM volume 3, capítulo de paging. Próximo gate: construção e caminhada de árvores sintéticas, alocação de tabelas, revisão de capacidades e integração validada em QEMU.

## Árvore experimental de paginação (host-only)

paging_tree mantém uma raiz e até 31 tabelas auxiliares de 512 entradas em armazenamento fornecido pelo chamador (128 KiB de entradas mais metadados). Os endereços físicos das tabelas são sintéticos; não representam os ponteiros do array. Cria níveis sob demanda, compartilha caminhos existentes, traduz endereços com deslocamento e recupera tabelas vazias após desmapeamento. Pré-valida capacidade e entradas antes de publicar, rejeita VA duplicado, alias físico dentro da mesma árvore, W+X e mapeamento do intervalo reservado para suas tabelas. Operações serializadas externamente, sem acesso direto à estrutura viva. O teste verifica ausência de alterações quando faltam tabelas e recuperação até a raiz. A busca linear por aliases é provisória, sem benchmark. Não valida propriedade de frames entre árvores, não integra vm_model, não trata bits de acesso em links alterados por hardware, não instala CR3, não invalida TLB, não executa código nem aplica isolamento real. Próximo gate: unir concessões do alocador e árvore, compatibilizar permissões do modelo lógico e codificador, validar capacidades da CPU e integrar ao boot somente após homologação.

## Integração experimental da árvore de paginação com concessões

paged_arena combina uma árvore sintética e a arena controlada para um único espaço lógico. Exige uma região contígua de 32 páginas de tabela dentro da janela do plano, todas excluídas do bitmap de dados, e responsabilidade do chamador por sua reserva exclusiva. As tabelas continuam armazenadas no array da árvore, não nos endereços físicos simulados. Cada mapeamento obtém uma concessão, inicializa os dados e publica a folha; falha de publicação devolve a concessão e limpa os dados. O rollback preserva os recursos e mapeamentos existentes, mas pode avançar geração/cursor e limpar a página tentada. O desmapeamento remove a folha antes de liberar a concessão. A leitura/escrita exige tradução, permissão e concessão correspondente, limitadas a uma página. O chamador inicializa apenas instâncias não ativas, serializa chamadas, evita aliases e não contorna a fachada. Falhas por corrupção interna não têm recuperação garantida. Não integra o vm_model multiespaço, não autentica proprietários, não aloca tabelas reais, não oferece sincronização de hardware ou invalidação de TLB. Próximo gate: integração multiespaço e revisão de capacidades antes de qualquer ativação de MMU.

## Múltiplos espaços com alocador compartilhado (host-only)

paged_spaces integra quatro árvores independentes de 32 tabelas com uma única arena de dados e até 256 registros de concessões. A região sintética contígua de 128 páginas para tabelas deve ser previamente reservada no plano e pertencer exclusivamente à instância. São 512 KiB de arrays de entradas, além de metadados; o limite e a reserva fixa são provisórios e não adequados à escala final. Os endereços de tabelas não correspondem aos arrays reais. Cada espaço recebe ID monotônico e epoch da instância; registros associam VA à concessão exata. A leitura e a escrita verificam a tradução, permissões e identidade da concessão. Destruir um espaço remove todos os seus mapeamentos e devolve seus frames, sem interferir nos demais. Em caso de corrupção interna, destruição pode falhar parcialmente; não há recuperação garantida. Falhas normais de capacidade devolvem concessões, mas podem avançar geração/cursor. O chamador confiável deve serializar operações, evitar aliases, não reinicializar durante uso nem contornar a fachada. IDs não são credenciais. Não há MMU, TLB, execução, autenticação, sincronização do novo modelo ou integração com boot. Próximo gate: revisar custo da reserva fixa, integrar capacidades de CPU e planejar materialização de tabelas em memória real com homologação em QEMU.

## Pool compartilhado de tabelas (substitui a reserva por espaço)

O modelo paged_spaces passa a usar paging_pool: 32 tabelas totais, quatro slots de raiz e 28 auxiliares distribuídos sob demanda. Links exigem nível e proprietário do slot coerentes. Tabelas vazias são recuperadas e zeradas. O fechamento de raiz exige ausência de filhos e entradas. O pool também rejeita aliases de frames de dados entre raízes. A reserva de endereços sintéticos passa de 128 para 32 páginas; armazenamento de entradas cai de 512 KiB para 128 KiB. sizeof das estruturas de tabelas no host x86-64: 524480 para 131152 bytes. A capacidade agregada diminui, portanto um espaço pode esgotar o pool e impedir novos mapeamentos dos demais; não há cotas, justiça ou expansão dinâmica da reserva. A busca de aliases permanece linear. As raízes inativas mantêm slots reservados. A capacidade de 256 concessões de dados é inalterada, mas sujeita às tabelas disponíveis. Os IDs de alto nível mantêm proteção contra reutilização de slots; a API interna do pool usa índices e não é uma interface de autenticação. Ainda host-only, serialização externa, sem MMU, TLB, acesso a RAM física ou modificação do boot. Próximo gate: capacidades de CPU e preparação de materialização de tabelas, sem ativação até homologação.

## Capacidades de paginação anunciadas pela CPU

paging_caps consulta CPUID sem acessar registradores privilegiados. Separa sondagem (nativa ou callback de teste) e política de compatibilidade conservadora para o codificador atual: MSR, PAE, long mode, NX, 32–52 bits físicos e largura linear de 48 ou 57 bits (57 exige LA57 anunciado, sem habilitá-lo). Larguras não anunciadas não recebem valores presumidos. Consultas respeitam os limites de folhas informados pela CPU. Uma falha da consulta deixa a saída inalterada. Base técnica: Intel SDM, instrução CPUID e volume 3, capítulo de paginação. A política avalia capacidades anunciadas, não verifica o estado de CR0/CR4/EFER, configuração de criptografia de memória, NXE ativo, configuração da máquina virtual ou suporte efetivo do boot. A consulta nativa pressupõe CPU x86 com CPUID disponível. Ainda não integrada a paged_spaces nem ao boot. Próximo gate: materialização verificável de tabelas em buffers controlados, revisão das capacidades e dos pré-requisitos de ativação antes de qualquer integração com hardware.

## Exportação binária offline de uma raiz de paginação

paging_image exporta uma raiz e suas tabelas alcançáveis em um buffer little-endian de 128 KiB, preservando as posições sintéticas do pool. Demais posições saem zeradas. Valida níveis, propriedade das tabelas, links, endereços, permissões de folhas, ausência de referências repetidas a tabelas e ausência de tabelas órfãs da raiz selecionada; rejeita metade superior e páginas abaixo de 64 KiB. Validação antecede escrita, preservando saída em rejeições. O chamador deve serializar acesso e manter buffers disjuntos. Não é validador global do pool: não certifica exclusividade dos frames de dados, propriedade real dos frames ou o conteúdo das demais raízes. A imagem é diagnóstica, não contém mapeamentos do kernel, não representa RAM física materializada e não deve ser instalada em CR3. Próximo gate: testar exportação a partir de operações reais do pool e concessões, conferir endereços e permissões com um leitor independente, preparar integração de boot somente em ambiente QEMU homologado.

## Snapshot de paginação por identidade de espaço

paged_snapshot seleciona a raiz pelo identificador vivo (epoch e ID), evitando que a reutilização de um slot permita exportação via identificador encerrado. Delega ao exportador estrutural existente. O leitor independente no teste interpreta as entradas little-endian, compara permissões e frames com os dados da arena e verifica remoções. Não é um validador global de propriedade de frames; o chamador deve preservar as invariantes de paged_spaces, serializar chamadas e usar buffers disjuntos. A imagem fica obsoleta após mutações e não mantém frames vivos. Não contém mapeamentos do kernel, não deve ser instalada em CR3 e não fornece isolamento real. Próximo gate: inventário de pré-requisitos de boot, estado de paginação e reserva real de frames; execução em QEMU antes de qualquer ativação.
