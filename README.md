# Gênesis OS

Kernel experimental independente, inicialmente x86-64. O sistema operacional Gênesis não é o aplicativo Íris e não contém memória, credenciais ou funcionalidades privadas da Íris.

## Estado atual

**Branch `lab`:** código-fonte Multiboot1 + transição para modo longo de 64 bits, paginação provisória de 1 GiB, leitura diagnóstica do mapa de memória Multiboot1, console VGA/COM1, IDT experimental de 32 vetores, handlers de exceção e um teste de `int3`. Inclui um autoteste da alocação de quatro páginas estáticas do próprio núcleo e um demonstrador de algoritmo round-robin, **sem** escalonamento real, processos ou isolamento.

**Branch `main`:** somente escopo documental até a homologação.

O bootstrap exige CPU x86-64 com PAE e MSR; um processador exclusivamente de 32 bits não inicia este kernel. Nenhuma versão é adequada para instalação em hardware pessoal. Não há sistema de arquivos, rede, drivers gráficos, processos de usuário ou UEFI nativo.

## Compilar no Linux x86-64

Requer `make`, Python 3, GCC + binutils ou Clang + LLD.

```bash
make clean check
# alternativa:
make clean check CC=clang LD=ld.lld
```

O comando verifica ELF/Multiboot e roda testes unitários **no computador de desenvolvimento**. Isso não comprova que o kernel inicializa.

Para comprovar a inicialização em máquina virtual BIOS, instale QEMU x86, GRUB para BIOS e xorriso (no Debian: `qemu-system-x86 grub-pc-bin grub-common xorriso`). A ISO usa GRUB para entregar o kernel ELF64 ao Multiboot1. Execute:

```bash
make smoke     # gera build/genesis.iso e verifica a saída serial
make smoke-matrix # repete com 128, 256 e 512 MiB
make smoke-cpus   # valida fabricante e assinatura nos perfis qemu64 e core2duo
make smoke-unsupported-cpu # verifica rejeição do perfil Pentium III de 32 bits
make run       # inicializa a mesma ISO, sem disco virtual
```

O smoke exige os marcadores `GENESIS_BOOT_STAGE0`, `GENESIS_IDT_CHECK: OK`, `GENESIS_MEMORY_MAP_CHECK: OK`, `GENESIS_FRAME_POOL_CHECK: OK`, `GENESIS_SCHEDULER_CHECK: OK` e `GENESIS_KERNEL_READY` pela COM1. Sem as ferramentas ou sem os marcadores, o teste falha. É uma prova em QEMU com BIOS virtual, não um teste de UEFI nativo, pendrive ou hardware físico.

## Arquitetura

Novo código de sistema tenderá a Rust `no_std`, com C/Assembly em bootstrap e interfaces específicas. O teste experimental C + Rust chama uma função `no_std` sem dependências de runtime, mas não integra Rust à compilação padrão. Para reproduzir com as ferramentas de boot acima:

```bash
rustup toolchain install 1.85.1 --profile minimal
rustup target add --toolchain 1.85.1 x86_64-unknown-none
make smoke-rust RUSTC='rustc +1.85.1'
```

O teste gera uma imagem separada em `build/rust` e exige o marcador `GENESIS_RUST_ABI_CHECK: OK`. Veja o [alvo bare-metal oficial](https://doc.rust-lang.org/rustc/platform-support/x86_64-unknown-none.html). A arquitetura final será definida por benchmarks, isolamento e manutenção, não por preferência ideológica de linguagem.

Veja `docs/ARCHITECTURE.md`, `docs/STATUS.md` e `AGENTS.md`.

## Isolamento e promoção

Sem GitHub Actions, sem rebase e sem atualizações de produção. A Íris privada permanece em `eron233/jarvis_core`. Alterações devem ser validadas em `lab`, depois promovidas apenas com evidência e autorização.

### IRQ de temporizador (somente QEMU)

`make smoke-pit` compila uma imagem experimental separada. Ela espera cinco
interrupções reais do PIT do PC virtual, via PIC remapeado, e volta com as
interrupções mascaradas. Não habilita escalonamento preemptivo e não é um teste
de precisão do relógio. Não use essa configuração em uma máquina física.

`make smoke-footprint` verifica no QEMU o início e o fim das páginas da própria
imagem do núcleo contra os segmentos do ELF e os limites do prefixo Multiboot1
e do mapa de memória lidos no boot. O teste não autoriza reutilizar
a memória de dispositivos, do firmware ou do carregador.

## Desktop experimental

A primeira importação de algoritmos portáveis e modelos de desktop está em [desktop/README.md](desktop/README.md). A biblioteca não integra o boot nem oferece aplicativos funcionais; a validação é pendente nesta revisão.
