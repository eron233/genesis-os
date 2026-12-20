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
