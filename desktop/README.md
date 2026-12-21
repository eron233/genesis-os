# Desktop nativo Gênesis: primeira etapa

O Gênesis ainda é um kernel bare-metal experimental. Esta biblioteca de algoritmos `no_std + alloc` não inicializa no Gênesis, não é uma implementação de GUI e não faz parte da imagem de boot. Precisa de um alocador antes de poder ser usada em ambiente bare-metal; os aplicativos finais devem rodar em userspace isolado.

## Componentes e substituições

| Aplicação planejada | Referência | Primeiro código | Dependências ainda ausentes |
|---|---|---|---|
| Tarefas | RustWTM | filtro por nome e wildcard | processos, métricas, IPC, autorização e interface |
| Arquivos | rexplorer | ranking de nomes e caminhos | VFS, operações de arquivo, volumes e interface |
| Pesquisa | WinRust + rexplorer | reutiliza ranking local | indexação incremental por eventos do VFS, escopo de permissões |
| Barra de tarefas | WinRust | modelo nativo inicial de janelas e foco | compositor, eventos, ícones e IPC |
| Menu Iniciar | WinRust | ranking compartilhado de candidatos | registro de aplicativos, lançamento por serviço autorizado |
| Disco | WinRust | contador lógico com overflow detectado | VFS, identidade de arquivos, tamanho físico, deduplicação e UI |
| Fotos | WinRust | cache de pixels por geração e tamanho | decodificadores, superfície gráfica, orçamento de memória |
| Navegador | Nimbo | projeto futuro; nenhum motor importado | rede, TLS, fontes, renderização, armazenamento, sandbox |

O shell não dependerá de Win32, registro, COM, NTFS MFT, Explorer ou serviços Windows. A indexação nativa deve respeitar as permissões do VFS; nenhum controle de processos ou limpeza de disco será ativado automaticamente. O navegador não é substituído pelo motor experimental do WinRust. Nimbo permanece um projeto separado até sua integração ser validada.

## Validação

Execute em um host com Rust 1.85.1 ou superior:
```sh
cargo test --manifest-path desktop/core/Cargo.toml --locked --offline
cargo check --manifest-path desktop/core/Cargo.toml --locked --offline --lib
cargo check --manifest-path desktop/core/Cargo.toml --locked --offline --lib --target x86_64-unknown-none
make clean check smoke-matrix
```
O alvo bare-metal precisa ser instalado previamente. Compilar a biblioteca para esse alvo não demonstra execução no kernel. A compilação, os testes e QEMU ainda não foram executados nesta importação. Não promover para main antes da validação. Testes dos módulos não equivalem a aplicativos completos.

## Ordem de integração

1. Validar a biblioteca separadamente e manter o boot existente sem regressões.
2. Consolidar memória, heap, processos de usuário, syscalls versionadas e IPC autenticado.
3. Implementar VFS e adaptadores de listagem, eventos e leitura; indexação e disco usam dados autorizados do VFS.
4. Implementar framebuffer, entrada, compositor e protocolo de janelas. Shell e visualizador ficam fora do kernel.
5. Conectar métricas e ações de processos a serviços autorizados; expor ações somente após controle de permissões.
6. Implementar interfaces completas dos aplicativos e medir RAM, latência e CPU sob carga equivalente. Integrar Nimbo somente após rede, isolamento e motor validados.

As origens e licenças estão em [THIRD_PARTY.md](THIRD_PARTY.md).

## Segunda etapa: modelos de aplicativos

- `explorer`: snapshots de diretório, listagem filtrada, ordenação e histórico limitado a 128 entradas em cada direção. O serviço VFS ainda deve fornecer entradas autorizadas; não há acesso a disco.
- `processes`: snapshots ordenados por sequência, seleção por PID + geração, filtros e ordenação por nome, memória e CPU. Não lê processos reais nem encerra processos.
- `launcher`: catálogo local de IDs de aplicativos e busca do menu Iniciar; nenhuma execução de comandos.
- `file_search`: ranking com limite de 256 resultados e limites de tamanho para entradas; evita armazenar todos os resultados intermediários. A classificação de nomes permanece uma heurística, não uma pesquisa linguística completa.

Os novos modelos são Rust próprio do Gênesis, utilizando os algoritmos importados anteriormente. O limite das listagens em memória é 16.384 registros; paginação e tratamento de falhas de alocação devem ser implementados nos futuros adaptadores. A identidade de processo é um modelo, não uma garantia de segurança do kernel. IDs de arquivo e aplicativo não são permissões. O ambiente desta revisão não disponibiliza rustc, Cargo ou QEMU, e a resolução DNS do GitHub para checkout falhou; testes adicionados, não executados.

## Terceira etapa: shell, preferências e contratos de serviços

- `shell`: estados de minimização, restauração, foco e fechamento; capacidade de 1024 janelas. IDs devem vir do compositor e não ser reutilizados enquanto eventos antigos puderem chegar. Não há compositor ou desenho de janelas.
- `notifications`: caixa local de até 128 mensagens, títulos até 256 bytes, corpos até 2048 bytes, leitura, descarte e modo silencioso (sem descartar histórico). A fila expulsa a mensagem mais antiga quando cheia; IDs são válidos apenas durante a vida da instância.
- `preferences`: formato binário versionado de 10 bytes, validação de tema, alinhamento, escala 75–300%, modo silencioso, movimento reduzido e arquivos ocultos. Armazenamento físico e interface ainda ausentes.
- `storage`: inventário de até 65.536 objetos únicos por volume, objeto e geração, sem dupla contagem de referências; rejeita conflito de tamanho e overflow. Mede bytes lógicos, não espaço físico ou espaço recuperável; sem varredura ou exclusão.
- `services`: traits locais para VFS, snapshots de processos e armazenamento atômico de preferências. Adaptador de atualização de tarefas preserva estado diante de erro. Não são protocolo de IPC nem mecanismos de autorização; a implementação confiável do serviço deve aplicar permissões.

Os limites são escolhas iniciais, sujeitos a benchmarks e paginação. Nenhum destes módulos acrescenta telemetria, acesso à rede ou dependências externas. 10 testes novos escritos, não executados. Nesta sessão foram verificadas a ausência de rustc/Cargo/QEMU e a falha de DNS para github.com no ambiente local. A compilação do kernel e o boot continuam pendentes; não promover para main.

## Quarta etapa: infraestrutura gráfica portável

- `geometry`: pontos e retângulos com limites semiabertos, interseção, translação verificada e coordenadas negativas.
- `raster`: desenho de retângulos e cópia opaca XRGB8888 com clipping, verificação de stride e buffer. Usa memória fornecida pelo chamador; não aloca e não acessa hardware. Limite inicial 8192 pixels por dimensão, não um orçamento total de VRAM.
- `input`: eventos normalizados de teclado, texto, mouse, scroll e perda de foco; reconhecimento local de Alt+Tab, Super+Espaço e Ctrl+Shift+Esc sem repetir ações ao manter tecla pressionada. Atalhos são escolhas experimentais; não há driver ou captura global.
- `workspace`: cena de até 16 áreas de trabalho e 1024 janelas, ordem de sobreposição, foco, minimização, restauração, movimentação e hit-test. O compositor futuro será a autoridade de IDs e eventos; a cena não implementa isolamento de processos.
- `widgets`: primeiro botão reutilizável, estados normal, hover, pressionado e desabilitado, desenho de fundo e cancelamento por perda de foco. Ainda sem texto, navegação por teclado ou acessibilidade semântica.

11 testes unitários novos. Nenhum compilado ou executado nesta revisão; verificação local confirmou ausência de rustc/Cargo/QEMU e falha de DNS no checkout Git. Não há alteração no boot. Próximo gate: executar toda a suíte e construir demonstração gráfica em buffer de memória; conectar a compositor e framebuffer reais somente após drivers e serviços validados. Os componentes acima são código próprio do Gênesis, não código gráfico importado de WinRust.

## Quinta etapa: fontes de diagnóstico, ícones e tema

- `typography`: alfabeto bitmap original de 5×10 pixels, letras latinas básicas, dígitos, pontuação selecionada e caracteres portugueses pré-compostos. Minúsculas são desenhadas como maiúsculas; demais caracteres recebem glifo substituto visível. Linha única, até 512 caracteres Unicode, escala inteira 1–4, clipping, sem alocação. Não é motor Unicode completo, não faz shaping, normalização, bidi ou leitura de fontes TTF/OTF.
- `icons`: 12 símbolos monocromáticos originais de 8×8 pixels, com escala inteira 1–8 e clipping, sem assets de terceiros.
- `theme`: cores semânticas claras e escuras, seleção explícita ou conforme sistema, métricas compartilhadas calculadas em 75–300% e propagação de preferência de movimento reduzido. As cores e métricas são provisórias; contraste e acessibilidade completos ainda não foram auditados. A escala do layout não implica escala fracionária dos glifos.

8 testes novos de geometria de desenho, clipping, entradas inválidas, limites e seleção de tema. Código escrito e publicado, não compilado: a busca local por rustc, Cargo, QEMU e resolução de github.com não retornou ferramentas/endereço. O kernel e o boot permanecem inalterados. Próximo gate: validar suíte e desenhar aplicações reais sobre buffer offscreen, antes de ampliar para fontes vetoriais e drivers.

## Sexta etapa: primeiros painéis de aplicações

- `app_views`: renderização offscreen de Arquivos, Tarefas, Iniciar, Pesquisa local e barra de tarefas. Usa os modelos existentes, ícones, tipografia e tema. Arquivos mostram nome e tamanho lógico; tarefas mostram nome e, quando há espaço, CPU amostrada e memória residente em MiB. Offset de listagem para arquivos/processos; busca e menu usam ranking limitado.
- Cada quadro contém regiões clicáveis geradas pelo mesmo layout que desenha a interface. Retornam intenções com IDs estáveis de processos/arquivos/janelas ou destinos opacos de pesquisa/aplicativos. Não executam comandos, abrem arquivos nem acessam processos. O controlador futuro deve verificar o snapshot e encaminhar apenas eventos autorizados; descartar regiões antigas quando redesenhar.
- Linhas incompletas e botões que não cabem ficam de fora da interação. Texto longo é recortado em limites Unicode, sem reticências; a fonte continua diagnóstica. O painel de tarefas usa colunas compactas; barra de tarefas usa ícones genéricos sem títulos. Não há edição de campo de pesquisa, navegação de teclado, scroll por evento, menu contextual, compositor, execução de aplicativos ou integração de drivers nesta etapa.
- As funções atuais filtram/ordenam snapshots a cada chamada, e formatam detalhes em strings; cache de linhas, invalidação e paginação serão necessários antes de medir desempenho.

5 novos testes offscreen escritos para seleção, clipping, IDs, busca e barra de tarefas. Nesta sessão, a verificação local não encontrou rustc, Cargo, QEMU ou resolução DNS do GitHub. Nenhum teste Rust executado, nenhum binário ou screenshot produzido. Não alterar o boot nem promover para main antes de validar.

## Sétima etapa: compositor experimental

- `compositor`: composição opaca de buffers XRGB8888 em superfície persistente, ordem de janelas conforme cena, clipping e retângulo de dano limitado à tela. Movimentação, substituição de buffer/redimensionamento, foco, minimização, fechamento e mudança de área invalidam as regiões necessárias. Não há alpha, aceleração GPU, driver, decoração de janelas ou redimensionamento por gesto.
- Orçamento inicial de 64 MiB de capacidade de buffers de clientes; não inclui saída, metadados, alocações temporárias ou memória externa. Cada janela usa um buffer integral. As alocações do chamador já ocorrem antes da admissão e ainda falta tratamento de OOM/paginação. Um único retângulo de dano pode redesenhar regiões intermediárias; não é benchmark.
- Roteamento de eventos normalizados por hit-test e foco, atalhos para shell e captura simples do botão esquerdo. Coordenadas permanecem na tela; o controlador deve traduzir para coordenadas locais, entregar cancelamento de foco/captura, validar IDs e evitar reutilização prematura. Não há roteamento isolado por processos nem protocolo IPC.
- `raster::blit_clipped` reutiliza a infraestrutura existente. Ao trocar a superfície, chamar `invalidate_all`; não misturar desenho externo entre quadros sem invalidação.
- Demonstração host-only com dados sintéticos e saída PPM, reunindo dois painéis e barra de tarefas. A barra é desenhada após composição, não é ainda uma camada interativa do compositor. Para reproduzir:

```sh
cargo test --manifest-path desktop/core/Cargo.toml --locked --offline
cargo run --manifest-path desktop/core/Cargo.toml --locked --offline --example offscreen -- /tmp/genesis-offscreen.ppm
```

Seis testes novos escritos, não executados. Nesta sessão a verificação direta constatou ausência de rustc, Cargo e QEMU, além de resolução DNS indisponível para github.com. Nenhuma imagem PPM, binário ou boot gerado. O compositor não integra a imagem do kernel. Próximo gate obrigatório: compilar/testar a biblioteca, rodar a demonstração e validar o boot existente antes da integração de drivers e serviços.

## Oitava etapa: ponte diagnóstica kernel/desktop

O escalonador em C continua sendo um demonstrador de IDs, sem processos ou troca de contexto. Adicionado exportador de snapshot GSD1 em C freestanding e consumidor Rust sem alocação, com limites, validação e rejeição de sequências repetidas. Um vetor de 32 bytes comum aos testes C e Rust define a interoperabilidade pretendida. A estrutura não é exibida como lista de processos reais e não entra na imagem de boot.

```sh
make test-desktop-bridge
cargo test --manifest-path desktop/core/Cargo.toml --locked --offline
```

O primeiro alvo compila/roda o teste C e compila o objeto freestanding sem ligá-lo ao kernel. Três testes Rust novos, não executados nesta sessão. Rust/Cargo/QEMU indisponíveis; boot e execução real do desktop seguem não verificados. Consulte docs/ARCHITECTURE.md para os gates restantes.

### Evidência do produtor C

Na revisão 3589681b2af1bba5681edd2de06e3531781bc524, os cinco arquivos C/header/teste do produtor foram reconstruídos localmente e seus hashes Git de blob comparados com os arquivos remotos: todos coincidiram. GCC (cc) e Clang compilaram e executaram o teste com `-Wall -Wextra -Werror -std=c11 -fsanitize=undefined`; ambos imprimiram `Scheduler snapshot: OK`. Ambos também compilaram o objeto freestanding com as flags do Makefile, e `nm -u` não apontou símbolos indefinidos. Isso valida o produtor e o vetor binário esperado no host, não a interoperabilidade executada com Rust nem boot. Não foi feito checkout integral, nem executado o alvo make completo.

## Nona etapa: planejamento de memória para serviços futuros

Adicionado `kernel/src/memory_plan.c`, ainda separado do boot, com bitmap para até 16.384 páginas, exclusão de reservas parciais, contagem sem duplicações e rejeição de intervalos inválidos. A implementação C acompanha as interfaces do bootstrap existente; novos componentes de aplicação continuam Rust. O mapa de regiões completo, alocação real, memória virtual e heap ainda não existem nesta integração.

`make test-memory-plan` reproduz testes unitários e o oráculo de 2.000 casos determinísticos. Localmente os três arquivos C/header/teste foram compilados com GCC e Clang, com AddressSanitizer e UndefinedBehaviorSanitizer; ambos imprimiram `Memory plan: OK`. Ambos os objetos freestanding foram compilados e `nm -u` não retornou símbolos indefinidos. Um oráculo Python equivalente ao script publicado passou 2.000 casos sintéticos usando biblioteca compartilhada GCC. Ainda não foi executado o alvo Makefile completo. Rust/Cargo/QEMU indisponíveis; DNS do GitHub impede checkout integral. Nenhuma RAM real foi acessada, nenhum boot validado.

## Décima etapa: adaptação do mapa de memória

O adaptador `memory_inventory` conecta os registros Multiboot1 ao planejador de páginas. Trata tipos desconhecidos como reservados, exclui o primeiro MiB e aceita reservas adicionais explícitas. Ainda não enumera todas as estruturas do carregador, nem autoriza alocação de RAM real.

Validação local: GCC e Clang compilaram e executaram `test_memory_inventory.c` com `-Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all`; ambos imprimiram `Memory inventory: OK`. Os objetos freestanding também compilaram; `nm -u` mostrou apenas a dependência esperada `genesis_memory_plan_build`. Código local reconstruído; a comparação dos hashes dos blobs é verificada após publicação. O alvo `make test-memory-inventory` não foi executado em checkout integral. Rust, Cargo e QEMU indisponíveis; DNS do GitHub sem resolução no ambiente local. Nenhum boot novo validado.

## Décima primeira etapa: reservas de metadados do carregador

Adicionado `boot_reservations` para construir até cinco intervalos de reservas de um snapshot sintético Multiboot1. O subconjunto estrito rejeita flags não suportadas, sobreposição, strings sem terminador, endereço fora do snapshot e entradas truncadas. Não é um inventário completo: módulos e outras referências continuam pendentes, bem como composição com o mapa real e validação do firmware. Não autoriza tocar RAM física.

Validação local: GCC e Clang compilaram e executaram os testes reconstruídos com `-std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all`; ambos imprimiram `Boot reservations: OK`. Os objetos freestanding foram compilados com `-ffreestanding -fno-builtin -O2`, sem símbolos indefinidos em `nm -u`. Testes incluem todas as 27 flags não suportadas, limites de snapshot, sobreposição e preservação do resultado anterior. O alvo `make test-boot-reservations` não foi rodado em checkout integral. Rust, Cargo e QEMU não encontrados no PATH; resolução DNS de github.com indisponível. O boot permanece inalterado.

## Décima segunda etapa: módulos e composição das reservas

Suporte a até 16 módulos Multiboot1 e 38 intervalos de reservas, validação dos descritores, nomes opcionais e exclusão dos payloads do plano. O novo ponto de entrada compõe as reservas e o mapa do mesmo snapshot, incluindo reservas adicionais fornecidas pelo chamador.

Validação local dos arquivos reconstruídos: GCC e Clang executaram tanto o teste anterior de reservas (atualizado para 26 flags rejeitadas) quanto o novo teste integrado, com AddressSanitizer e UndefinedBehaviorSanitizer; ambos passaram. No caso integrado, 11 de 16 páginas permanecem disponíveis após excluir metadados, módulo e reserva adicional. Objetos freestanding compilados com -ffreestanding -fno-builtin -O2; nm -u mostrou somente genesis_memory_inventory, após eliminar chamadas implícitas a memcpy/memset geradas pelo Clang. Os hashes dos arquivos serão conferidos após publicação. Não houve checkout integral ou execução dos alvos Makefile completos. Rust, Cargo, QEMU e DNS para github.com indisponíveis no ambiente local. Boot inalterado.

## Décima terceira etapa: reserva de memória de vídeo

Implementado validador de framebuffer Multiboot1 e conectado ao inventário experimental. GCC e Clang executaram o teste isolado do validador com AddressSanitizer e UndefinedBehaviorSanitizer e ambos passaram; objetos freestanding sem símbolos indefinidos. O teste de integração com o planejador foi escrito, ainda não executado nesta revisão inicial. O boot permanece inalterado. Rust, Cargo e QEMU não encontrados no PATH. Nenhum acesso ao hardware ou alocação de RAM física.

## Décima quarta etapa: concessões de páginas e fechamento do teste de framebuffer

Adicionado page_leases, alocador de metadados experimental com bitmap, identidade de proprietário e geração por concessão. Rejeita plano inconsistente, falta de capacidade, dono errado, dupla liberação e concessão antiga dentro da mesma instância. Teste local com GCC e Clang, AddressSanitizer e UndefinedBehaviorSanitizer: ambos passaram; ambos compilaram objetos freestanding sem símbolos indefinidos. Limite inicial de 256 concessões simultâneas; sem RAM física, autenticação, concorrência, limpeza ou integração ao boot.

Fechada a pendência da etapa anterior: o teste de integração do framebuffer com o planejador passou com GCC e Clang e ambos os sanitizadores. Os nove arquivos do teste reconstruídos localmente correspondem aos hashes Git da revisão 6738314e724dfce1b65d6bda863570f44dd26a53, incluindo os três headers, o header de framebuffer, os quatro arquivos C e o teste. Nenhum checkout integral ou alvo Makefile completo executado. Rust, Cargo e QEMU não encontrados no PATH; github.com não resolve no ambiente de compilação. Não promover para main.

## Décima quinta etapa: ciclo de vida integrado de páginas

Concessões agora incluem epoch da instância fornecido pelo chamador confiável, além de geração e proprietário. Rejeição de concessões antigas entre instâncias com epochs distintos. O limite de 256 concessões permanece; metadados aproximados de 10 KiB. Não reinicializar instância ativa nem reutilizar epoch.

Validação local: arquivos reconstruídos a partir dos blobs da revisão e modificados; GCC e Clang, com -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -g -no-pie, executaram o teste unitário e o teste integrado de 10.000 iterações, ambos aprovados nos dois compiladores. O teste usa 64 páginas sintéticas (55 disponíveis) e confere o bitmap a cada iteração. Objetos page_leases freestanding com -ffreestanding -fno-builtin -O2 compilados em ambos, sem símbolos indefinidos em nm -u. Não executado o alvo Makefile completo. Rust, Cargo e QEMU indisponíveis no PATH; github.com não resolve no ambiente de compilação. Sem alteração do boot, acesso a memória física ou garantia de isolamento.

## Décima sexta etapa: limpeza de páginas

Novo módulo page_arena com memória sintética, limpeza de 4096 bytes por concessão e liberação, leitura/escrita limitada a uma página e validação de identidade. Testes verificam ausência de dados anteriores ao reutilizar página por outro proprietário, rejeição de concessões antigas, limites, bytes sentinela e preservação de uma página reservada. GCC e Clang executaram o teste local com -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -g -no-pie: ambos imprimiram Page arena: OK. Objetos freestanding com -ffreestanding -fno-builtin -O2 compilados em ambos; nm -u mostrou somente as três funções esperadas de page_leases. Os arquivos de dependência locais correspondem aos hashes publicados da etapa anterior. O alvo Makefile completo não foi executado. Rust, Cargo e QEMU não encontrados no PATH; github.com não resolveu no ambiente local. Sem alteração do boot.

## Décima sétima etapa: sincronização da arena

Novo adaptador com operações atômicas de tentativa de trava para serializar concessão, leitura, escrita, limpeza, liberação e estatísticas. Teste concorrente com oito threads e quatro páginas disponíveis (uma quinta reservada): 8.000 ciclos por execução, conferindo identidade, ausência de concessões simultâneas duplicadas no cenário, dados zerados, conteúdo escrito, rejeição de acessos antigos e preservação dos sentinelas. GCC e Clang executaram o teste concorrente e a regressão da arena com -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -g -no-pie (pthread no teste concorrente), todos aprovados. Uma execução adicional GCC com -fsanitize=thread -g -no-pie -pthread também aprovou 8.000 ciclos, sem relatório de corrida. Objetos freestanding com -ffreestanding -fno-builtin -O2 compilados em ambos; nm -u contém apenas as cinco funções esperadas de page_arena. Dependências locais conferidas por hashes Git. Alvo Makefile completo não executado. Rust, Cargo e QEMU ausentes no PATH; github.com não resolve no ambiente local. Testes em memória sintética, não em RAM física ou kernel inicializado.

## Décima oitava etapa: modelo de memória virtual

Modelo experimental C vm_model com oito espaços, 128 mapeamentos, endereços distintos por espaço, permissões R/W/X e rejeição de W+X, desmapeamento com limpeza. Teste local de arquivos reconstruídos: GCC e Clang compilaram e executaram com -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -g -no-pie. Ambos imprimiram Virtual memory model: OK. Objetos freestanding compilados com -ffreestanding -fno-builtin -O2; nm -u mostrou somente cinco funções esperadas de page_arena. Cinco dependências locais conferidas por hashes Git. Teste inclui mesmo endereço em dois espaços com dados diferentes, rejeição de escrita em páginas R/RX, limites, esgotamento, identidade antiga e preservação da página reservada. Não executado alvo Makefile integral. Rust, Cargo e QEMU ausentes no PATH e github.com sem resolução no host. O modelo não usa MMU nem está ligado ao boot; todas as operações requerem serialização externa. Sem alegação de isolamento real.

## Décima nona etapa: sincronização do modelo virtual

Novo vm_sync serializa criação/encerramento de espaços, mapeamento, desmapeamento, leitura, escrita e estatísticas com trava atômica sem espera interna. Teste concorrente com oito threads e oito páginas disponíveis, uma reservada: 4.000 ciclos por execução e disputa de oito threads pelo mesmo mapeamento, com apenas uma vencedora. Conferidos dados zerados, conteúdo escrito, rejeição após desmapear, permissão de leitura sem escrita e preservação da página reservada. GCC e Clang executaram com -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -g -no-pie -pthread; ambos passaram. GCC com -fsanitize=thread -g -no-pie -pthread executou mais 4.000 ciclos sem relatório de corrida. Objetos freestanding compilados com as flags CFLAGS do Makefile em ambos; nm -u apontou apenas as oito funções esperadas de vm_model. Sete arquivos de dependência reconstruídos localmente conferidos por hashes Git. Não executado o alvo Makefile completo; Rust, Cargo e QEMU ausentes no PATH e github.com sem resolução no host. Modelo lógico, sem MMU ou alteração do boot.

### Validação complementar da sincronização virtual

Preservada a implementação vm_sync já publicada na revisão badd4f30b79e76b51e1ca1150b2e4054a64eaa95; adicionado test_vm_lifecycle_sync.c. Reconstruídos localmente os sete arquivos base de vm_model/arena/leases/plano e os dois arquivos vm_sync, com hashes Git idênticos aos do repositório. O novo teste executou 4.000 ciclos completos em oito threads com GCC e Clang (AddressSanitizer e UndefinedBehaviorSanitizer, -std=c11 -Wall -Wextra -Werror -O1 -g -no-pie -pthread -fno-sanitize-recover=all), e mais 4.000 com GCC ThreadSanitizer, sem relatório de corrida. Total: 12.000 ciclos nesta validação da implementação publicada. Todos passaram, incluindo disputa por mapeamento (um vencedor), W^X, espaços encerrados, preservação de sentinelas e recuperação de recursos. Não executado checkout integral ou alvo Makefile completo. Rust, Cargo e QEMU não encontrados no PATH; raw.githubusercontent.com não resolveu. Modelo host-only, boot inalterado. Um commit concorrente da mesma etapa já havia avançado a branch, portanto não foi aplicado o commit alternativo; apenas a cobertura adicional foi incorporada.

## Vigésima etapa: codificador de paginação x86-64

Novo paging_codec, independente do modelo VM, sem acesso a hardware. Teste local GCC e Clang: -std=c11 -Wall -Wextra -Werror -O1 -g -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all. Ambos imprimiram Paging codec: 10000 round trips OK; cada execução inclui 10.000 casos determinísticos de índices e codificação/decodificação, além de 336 combinações de largura/permissão e casos-limite. Objetos compilados com -ffreestanding -fno-builtin -O2; nm -u sem saída em ambos. Hashes Git locais: header 00490cab0a402c96ca88fb4014e6521b0844580c, fonte ce1c05ed00fd0c9948081315f2996ef357c14c48, teste 65001aaf5c3092f9767b9b27ebcc5c4cea3b7e00. Não executado Makefile completo; Rust, Cargo e QEMU ausentes no PATH. Nenhuma alteração do boot ou prova de isolamento real.

## Vigésima primeira etapa: árvore de paginação experimental

Adicionado paging_tree, com até 32 tabelas sintéticas, mapeamento, tradução e desmapeamento com recuperação de níveis vazios. GCC e Clang executaram o teste local com -std=c11 -Wall -Wextra -Werror -O1 -g -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all: ambos imprimiram Paging tree: 1000 map/translate/unmap cycles OK. Testados também esgotamento com preservação do estado, compartilhamento de caminho, rejeição de alias, regiões das tabelas, desalinhamento e W+X. Ambos compilaram o objeto com -ffreestanding -fno-builtin -O2; nm -u contém apenas quatro funções esperadas de paging_codec. Dependências locais conferidas pelos hashes da revisão 3338d292af0bd6023e042a48f68901a446f1f605. Hashes locais dos novos arquivos: header 2821eb9ece9017f4b0bbb6eb7382f5c298ac99b2, fonte 1b430417ec14b059517b149abdebec4351dbc303, teste 0f6048d9036fe1ea84d6027a0ce3c0e778c2f3d1. Não executado Makefile integral; Rust, Cargo e QEMU não encontrados no PATH. Sem alteração do boot, uso de MMU ou propriedade real de páginas.

## Vigésima segunda etapa: paginação e concessões integradas

Adicionado paged_arena para um espaço sintético, com reserva de 32 tabelas, concessões de páginas de dados, rollback de esgotamento, permissões R/RW/RX, leitura/escrita e limpeza após desmapeamento. Nove dependências locais reconstruídas/copiadas e verificadas por hashes Git: paging_codec.h/c, paging_tree.h/c, memory_plan.h, page_leases.h/c, page_arena.h/c. GCC e Clang executaram o teste com -std=c11 -Wall -Wextra -Werror -O1 -g -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all, ambos imprimiram Paged arena: 1000 lifecycles and exhaustion rollback OK. Total de 2.000 ciclos; 15 páginas disponíveis em uma janela sintética de 48, recuperação integral, página extra e região reservada intactas, sentinelas externas preservadas. Objetos freestanding compilados em ambos com -ffreestanding -fno-builtin -O2; nm -u mostrou somente 12 funções esperadas dos módulos existentes. Hashes locais: header c7a71d402b0dc8c22153e53f988cd59c3f015e16, fonte 2450f9d6f874ed5254e347b3eab84feb232e38bf, teste e2cf066077cc3eb5bfc3da84a7c0a7e3d4070900. Não executado Makefile integral; git ls-remote falhou por DNS, Rust, Cargo e QEMU ausentes no PATH. Sem alteração do boot ou ativação de hardware.

## Vigésima terceira etapa: múltiplos espaços de paginação

Novo paged_spaces com quatro espaços, 256 concessões totais, tabelas independentes, recuperação automática de páginas ao encerrar espaço e rejeição de IDs antigos. Nove dependências copiadas da validação anterior; hashes Git locais correspondem aos blobs das etapas anteriores (memory_plan.h, page_arena.h/c, page_leases.h/c, paging_codec.h/c, paging_tree.h/c). GCC e Clang executaram o teste com -std=c11 -Wall -Wextra -Werror -O1 -g -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all. Ambos imprimiram Paged spaces: 1000 dual-space lifecycles OK. Total de 2.000 ciclos de dois espaços, além de esgotamento de espaços, tabelas e páginas, rejeição de permissões incompatíveis e IDs antigos, recuperação completa, preservação dos bytes reservados e sentinelas. Objetos com -ffreestanding -fno-builtin -O2 -Wall -Wextra -Werror aprovados; nm -u mostrou somente 13 funções dos módulos existentes. Hashes Git locais dos novos arquivos: header fdc505f12c9559a9797ddf3d2e7164ba503d7f63, fonte fe58e60888a830a4b70451e214f127e5f403e02b, teste 9936ce0c7f372e9a5ea78deb93c221f039675006. Não executado Makefile integral; Rust, Cargo e QEMU não encontrados no PATH. Sem alteração de boot ou isolamento real por hardware.

## Vigésima quarta etapa: redução da reserva de tabelas

Substituídas as quatro árvores fixas de paged_spaces por pool compartilhado com quatro raízes e 28 tabelas auxiliares. Medição de sizeof em GCC e Clang no host x86-64: 524480 -> 131152 bytes para estruturas de tabelas. Reserva de entradas e endereços sintéticos: 512 -> 128 KiB (redução de 75%). A capacidade agregada diminui; expansão e cotas permanecem pendentes.

Testes locais reais em /tmp/genesis-shared com GCC e Clang, -std=c11 -Wall -Wextra -Werror -O1 -g -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all: test_paging_pool e test_paged_spaces aprovados em ambos. Cada execução integrada realizou 1000 ciclos de dois espaços, total de 2000. O teste direto verificou redistribuição de tabelas, esgotamento sem alteração de estado, aliases entre raízes, recuperação e zeragem de tabelas. Objetos paging_pool e paged_spaces compilados com -ffreestanding -fno-builtin -O2 -Wall -Wextra -Werror; nm -u somente funções esperadas. Oito dependências conferidas pelos hashes Git das etapas anteriores. Não executado checkout integral nem alvo Makefile completo; Rust, Cargo e QEMU não encontrados no PATH. Sem ativação de hardware ou integração ao boot.

## Vigésima quinta etapa: capacidades de paginação da CPU

Novo paging_caps com sondagem CPUID somente leitura e política de compatibilidade. Teste local realizado em /tmp/genesis-caps com GCC e Clang, -std=c11 -Wall -Wextra -Werror -O1 -g -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all. Ambos aprovaram 65.536 pares de larguras e 16 combinações de recursos, além de casos de folhas ausentes, falha de consulta e leitura nativa. Host x86-64 anunciou physical=46 linear=48 NX=1 compatible=1 nos dois executáveis; isso não significa que o Gênesis iniciou. Ambos compilaram o objeto com as flags freestanding do kernel (incluindo -m64 -mcmodel=large -mno-red-zone -mgeneral-regs-only); nm -u sem saída. Hashes Git locais: header c5111b28349f46e091e9eeb8b25bbeab8779e8d9, fonte 265a553ad26f60dfb8de8e6937f1a0f61021daef, teste 48906ca602f65605bb9a656ca58ae23199ef1324. Rust, Cargo e QEMU não encontrados no PATH. Não executado Makefile integral, sem acesso privilegiado, alteração do boot ou ativação de MMU.

## Vigésima sexta etapa: imagem de paginação offline

Adicionado paging_image com exportação binária de uma raiz e validação estrutural prévia. Testes locais em /tmp/genesis-image: GCC e Clang com -std=c11 -Wall -Wextra -Werror -O1 -g -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all executaram test_paging_image; ambos imprimiram Paging image: export and 11 rejection scenarios OK. Cada execução comparou 16.384 entradas exportadas com a fixture, sentinelas e exclusão de outra raiz; 11 configurações inválidas mantiveram todos os bytes e endereço de saída inalterados. Testado também tamanho incorreto. Objetos com -ffreestanding -fno-builtin -O2 aprovados; nm -u mostrou somente genesis_x86_leaf_decode e genesis_x86_table_link. Três dependências reconstruídas conferidas por hashes Git: paging_codec.h/c e paging_pool.h. O teste usa fixture sintética montada pelo teste, não executa paging_pool.c nem paged_spaces.c. Hashes locais: header 675171f91fb478731f286a24dc5162e54c0337c8, fonte 5d56ea36405071662426feaec124be91bf08dd73, teste 2867fa4d476011c07725313de03dcc40b44f886e. Rust, Cargo e QEMU não encontrados no PATH. Alvo Makefile integral não executado. Sem alteração de boot, MMU ou registradores.

## Vigésima sétima etapa: integração do snapshot de paginação

Novo paged_snapshot seleciona imagens pela identidade ativa do espaço. Teste test_paged_snapshot.c usa quatro espaços e doze mapeamentos por ciclo, leitor independente de entradas little-endian, verificação de permissões, dados, frames distintos, exclusão de outras raízes, remoção e recuperação. Local /tmp/genesis-integrated: 13 dependências reconstruídas ou copiadas com hashes Git idênticos aos blobs da revisão. GCC e Clang executaram com -std=c11 -Wall -Wextra -Werror -O1 -g -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all. Ambos imprimiram Paged snapshot: 128 four-space cycles, 1024 exports OK. Total: 256 ciclos de quatro espaços, 2048 exportações válidas e 768 rejeições (epoch incorreto, tamanho incorreto, ID encerrado), preservando saídas nas rejeições e recuperando todos os recursos. Objetos freestanding compilados em ambos com -ffreestanding -fno-builtin -O2; nm -u mostrou apenas genesis_paging_image_export. Hashes locais: header 969eea71c98b304cc6b661ff914e4bfed392e6d1, fonte 43b56a821cea84adaafa24c13ef753d59e82db6b, teste 3b649e2f3dd149591ce24a417a3b24a8527ae415. Git direto falhou por DNS; Rust, Cargo e QEMU ausentes no PATH. Não executado alvo Makefile integral. Sem alteração de boot, MMU ou registradores.
