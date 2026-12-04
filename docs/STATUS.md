# Gênesis OS: estado do laboratório

## 2026-12-04: primeiros intervalos dos dados do carregador

- O boot registra o prefixo de 52 bytes efetivamente lido do Multiboot1 e o intervalo exato do mapa de memória. Antes de ler o mapa, valida limites do primeiro GiB, flag, tamanho e ausência de sobreposição com o prefixo.
- O smoke de footprint confere também os dois intervalos no QEMU e rejeita sobreposição entre eles ou com a imagem do núcleo. A imagem anterior falhou por não informar o prefixo. O teste unitário exercita truncamento, limites, sobreposição e metadados sem mapa.
- Isto não cataloga toda a estrutura Multiboot1 nem suas referências, e não substitui as reservas de firmware e dispositivos. As páginas entregues durante o boot continuam limitadas à arena estática própria.

## 2026-12-04: o núcleo identificou as páginas da própria imagem

- `make smoke-footprint` confronta o intervalo impresso no QEMU com o envelope, alinhado em páginas, dos segmentos carregáveis do ELF. A medida inclui a memória sem bytes no arquivo, como BSS, pilha e as páginas estáticas do núcleo.
- A checagem revelou que o Clang podia deixar `.lbss` depois do marcador de fim, embora o boot parecesse normal. O linker passou a reunir explicitamente as seções grandes de código, dados e BSS antes do marcador. O teste falhou antes da correção e passou com GNU ld e LLD.
- O intervalo é só diagnóstico. Ainda faltam os intervalos dos dados do carregador e outras reservas externas; nenhuma página nova foi entregue ao alocador a partir do mapa do firmware.

## 2026-12-04: cinco interrupções do temporizador no QEMU

- `make smoke-pit` gera uma imagem opcional em `build/pit`. IRQ0 é a única linha liberada; as interrupções acordam o processador em `hlt`, são confirmadas uma a uma e a imagem volta com ambos os PICs mascarados. O smoke exige cinco interrupções antes de o núcleo ficar pronto. A imagem padrão permanece sem o probe.
- A imagem anterior falhou com o novo requisito. A imagem experimental passou em 128, 256 e 512 MiB e nos perfis qemu64/AuthenticAMD e core2duo/GenuineIntel. O tempo limite é do teste no host; não é driver para máquinas físicas, relógio calibrado ou scheduler preemptivo.
- Uma imagem de controle sem EOI travou esperando a repetição e foi rejeitada pelo tempo limite do smoke. A suíte teve 19 testes Python e sete executáveis C; a variante C + Rust + PIT também inicializou.
- Referência de `STI` e `HLT`: [manual Intel de instruções](https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html). O probe não instala em disco e não modifica BIOS.

## 2026-12-04: primeira chamada Rust bare-metal no emulador

- A função da revisão `b5be79e` é compilada como objeto Rust `no_std` para `x86_64-unknown-none`, ligada ao núcleo experimental e chamada pelo C em três vetores conhecidos. `nm -u` não encontrou símbolos indefinidos no objeto Rust; a imagem padrão não contém o símbolo. O carregamento padrão ainda não exige Rust.
- A imagem C + Rust passou os 16 testes Python, sete executáveis C e boot com Rust 1.85.1, GCC e GNU ld. Com Clang/LLD 19.1.7, a imagem mista também passou os testes e boots de 128/256/512 MiB. O marcador novo falhou na imagem anterior e apareceu nas duas novas compilações antes de `GENESIS_KERNEL_READY`.
- É uma prova de ABI e ligação, não uma migração do núcleo, um scheduler Rust nem dependência de runtime Linux. Próximo: avaliar um componente pequeno e não crítico depois de estabilizar o inventário de memória.

## 2026-12-04: reprodução com GCC e Clang

O código de c9d5b26 foi compilado do zero com GCC 14.2/GNU ld e com Clang 19.1.7/LLD 19.1.7. Ambos passaram o mesmo roteiro no QEMU 10.0.13: 15 testes Python, sete executáveis C, cinco boots positivos e rejeição diagnosticada do perfil Pentium III. Não é comparação de desempenho nem validação em hardware. Para repetir, execute de modo sequencial para limpar a imagem entre compiladores:

```bash
make clean check smoke-matrix smoke-cpus smoke-unsupported-cpu CC=gcc LD=ld
make clean check smoke-matrix smoke-cpus smoke-unsupported-cpu CC=clang-19 LD=ld.lld-19
```

## 2026-12-04: alocação demonstrada no boot em arena própria

- O núcleo reserva quatro páginas alinhadas (16 KiB) na própria imagem. Durante o boot, o protótipo entrega as quatro páginas, verifica esgotamento, escreve e lê padrões diferentes no início e no fim de cada página, devolve uma página e confirma sua reutilização e a rejeição de devolução dupla.
- O smoke rodado contra a imagem anterior falhou pela ausência de `GENESIS_FRAME_POOL_CHECK: OK`. Depois da integração, `make clean check smoke-matrix smoke-cpus smoke-unsupported-cpu` passou: 15 testes Python, sete executáveis C, cinco boots positivos e um teste do perfil incompatível.
- O teste não aloca a RAM descoberta no mapa, não usa regiões do GRUB/firmware e não implementa heap, memória de processos ou alocação concorrente. A escolha de uma arena física dinâmica continua dependente de um inventário completo das reservas.

## 2026-12-04: diagnóstico antes de entrar em modo de 64 bits

- O bootstrap testa CPUID, PAE, MSR e long mode antes de habilitar a paginação de 64 bits; preserva o ponteiro do Multiboot. Se a CPU não atende ao mínimo, tenta imprimir a causa em COM1 e para, sem entrar no kernel. A espera pelo transmissor tem limite.
- No perfil Pentium III de 32 bits, a revisão anterior saía do QEMU sem mensagem; nesta, a VM anuncia `GENESIS_CPU_UNSUPPORTED` e o núcleo não é alcançado. O roteiro não considera silêncio, saída do emulador ou mensagem duplicada como sucesso.
- `make clean check smoke-matrix smoke-cpus smoke-unsupported-cpu`: 15 testes Python, sete executáveis C, cinco boots positivos e um teste de CPU incompatível no QEMU. Não identifica o processador do PC físico nem promete compatibilidade com ele.

## 2026-12-04: diagnóstico de CPU e perfis no emulador

- O núcleo lê o identificador de fabricante e família/modelo/revisão via CPUID e mostra apenas esses dados na serial. Não consulta números de série, não transmite telemetria e não altera frequências ou opções de firmware.
- `make clean check smoke-matrix smoke-cpus` passou: 14 testes Python, sete executáveis C e cinco boots em QEMU. Na máquina virtual com 256 MiB, o perfil `qemu64` mostrou `AuthenticAMD / 15.107.1` e `core2duo` mostrou `GenuineIntel / 6.15.11`; o roteiro cobra o fabricante esperado. A matriz de 128/256/512 MiB continuou verde. Isso testa modelos emulados, não certifica CPUs físicas nem mede desempenho.

## 2026-12-04: seleção de arena exclui regiões ocupadas

- Seletor isolado procura uma faixa contígua, alinhada a 4 KiB, dentro de uma entrada de RAM utilizável. Exclui qualquer sobreposição, mesmo parcial, com entradas do firmware não utilizáveis e uma lista explícita de regiões ocupadas fornecida pelo chamador. Valida o mapa inteiro antes de escolher uma faixa e limita tamanho da janela, número de registros e páginas.
- O teste de integração usa um mapa sintético com região reservada de um byte sobreposta à RAM, estruturas ocupadas e trechos contíguos insuficientes; seleciona uma faixa válida e passa ao protótipo. Rejeita mapa truncado, lista ausente e janela exagerada sem alterar o resultado anterior. Teste passou também com UBSan. `make clean check smoke-matrix`: 13 testes Python, seis executáveis C e três boots QEMU.
- Ainda não ligado ao boot: falta enumerar todas as regiões que o bootstrap precisa preservar. Nenhuma página física nova foi tocada durante os três boots dessa rodada.

## 2026-12-04: protótipo de páginas em arena delimitada

- Componente independente seleciona e devolve até 64 páginas de 4 KiB de uma arena fornecida pelo chamador. Valida alinhamento, limites, esgotamento, devolução dupla e transbordamento; o teste cobre o último bit da máscara. Não acessa a memória das páginas nem está ligado ao boot.
- `make clean check smoke-matrix` passou: 13 testes Python, cinco executáveis C e os três boots QEMU. Para integrar, ainda falta construir uma arena que exclua comprovadamente as regiões ocupadas (kernel, estruturas de boot e recursos reservados). O protótipo não implementa concorrência, limpeza ou gerenciamento de toda a RAM.

## 2026-12-04: mapa de memória e matriz de boot

- O bootstrap preserva o ponteiro Multiboot1 de 32 bits ao entrar no núcleo x86-64. O núcleo lê o mapa na região inicial mapeada, valida tamanho/limites e publica na serial o número de entradas e a soma da RAM marcada como utilizável. Não reserva nem aloca páginas ainda; a soma não é um inventário de páginas livres.
- `make clean check smoke-matrix` passou: 13 testes Python, quatro executáveis de teste C e três boots BIOS/TCG no QEMU 10.0.13. Cada boot encontrou sete entradas. Totais anunciados: 133692416 bytes (VM 128 MiB), 267910144 bytes (256 MiB), 536345600 bytes (512 MiB).
- Testes rejeitam mapa truncado, registro menor que o previsto, transbordamento de endereço e relatório serial repetido ou incompatível com a RAM da VM. A ISO não conecta disco virtual e não valida pendrive, UEFI ou hardware físico.

## 2026-12-04: boot comprovado no QEMU

- Fontes da revisão base `a06ef08397d3d063652f6705d924a9bc02534558` obtidas pelo GitHub e recompiladas com GCC 14 e GNU ld. O caminho antigo `-kernel` falhou no QEMU 10.0.13 com rejeição explícita do ELF64.
- `make clean check smoke` passou depois da correção: ELF/Multiboot verificado, três executáveis de teste C e 12 testes Python, incluindo rejeição do carregador direto e preservação do diagnóstico.
- `build/genesis.iso` sobe via GRUB Multiboot1 no QEMU (BIOS, TCG, 256 MiB), sem disco virtual. Marcadores seriais: `GENESIS_BOOT_STAGE0`, `GENESIS_IDT_CHECK: OK`, `GENESIS_SCHEDULER_CHECK: OK`, `GENESIS_KERNEL_READY`. O check do scheduler ainda é apenas um demonstrador.
- Não testado: UEFI, pendrive, hardware físico, processos de usuário ou desempenho. A `main` permanece documental.

## Histórico: 2026-10-16

## Código publicado
Bootstrap x86-64, IDT de 32 exceções, stubs, diagnóstico serial, demonstrador de scheduler, verificador ELF e testes em `lab`. A `main` permanece apenas documental.

## Verificação local desta etapa
- Compilação/link ELF64 x86-64 com GCC/GNU ld: passou.
- Compilação/link com Clang/LLD: passou.
- 10 testes Python aprovados no artefato de desenvolvimento.
- Testes C de round-robin, codificação IDT e layout trap frame aprovados.
- Verificação estática ELF e Multiboot1 aprovada.
- `make smoke`: NÃO aprovado, pois o QEMU não está instalado neste ambiente.
- Sem demonstração de boot real nem prova de execução de `int3` em máquina virtual.
- Rust `no_std` ainda não integrado ou testado.
- Código da branch remota publicado, mas **não compilado novamente diretamente do checkout remoto** por indisponibilidade de rede Git no ambiente de testes. Os testes mencionados foram no pacote de trabalho local equivalente; diferenças de empacotamento remoto ainda dependem de checkout independente.

## Gates
1. Manter `make clean check smoke-matrix` verde no `lab`.
2. Antes de propor instalação, definir a máquina de referência e validar o boot em mídia removível sem escrita em disco; não inferir esse resultado da ISO no QEMU.
3. Introduzir testes de exceções e limites de memória com evidências.
4. Introduzir toolchain Rust `no_std` reproduzível, então avançar para memória física e virtual.
5. Não promover para `main` antes do boot validado.
