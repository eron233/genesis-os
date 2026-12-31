# Gênesis OS: regras de desenvolvimento

- Projeto independente de Íris, Nexus-world e RR; não alterar outros repositórios.
- Branch `lab` para experimentos. `main` só após compilação, boot real e homologação.
- Um kernel compilado não é um kernel inicializado: verificar QEMU com saída serial.
- Preferir Rust no_std para novos componentes, após toolchain e linking misto validados.
- Assembly e C são permitidos nos estágios de boot e interfaces de arquitetura.
- Interfaces de hardware perigosas devem permanecer pequenas, explícitas e auditáveis.
- Não importar memórias, chaves, pesos, runtime ou funções privadas da Íris.
- Não usar GitHub Actions, git rebase, publicação de produção ou force push.
- Não anunciar compatibilidade, desempenho ou segurança sem testes reproduzíveis.
- Registar mudanças e provas em documentação técnica, sem relatórios dispersos.

## Diretriz de evolução tecnológica Rust-first — 21/12/2026

Decisão do mantenedor: direcionar a evolução futura do código próprio para Rust, com foco em mínimo consumo de recursos independentemente do hardware, melhor desempenho verificável, segurança e qualidade. Este registro é planejamento; não autoriza iniciar uma reescrita agora, interromper tarefas vigentes ou antecipar a migração em detrimento das prioridades Nimbo (21/12) e Fudmix (correção a partir de 22/12, lançamento pretendido 26/12). Nenhum prazo de migração foi definido.

Rust será a linguagem prioritária do núcleo, backend, serviços, processamento e aplicações nativas quando a migração for iniciada. HTML/CSS, SQL, APIs de plataforma, linguagens de integração indispensáveis e dependências não Rust justificadas permanecem permitidos; não sacrificar compatibilidade, acessibilidade, segurança ou funcionalidade por pureza de linguagem. Antes de cada substituição: inventariar código e dependências, definir contratos e testes de equivalência, medir baseline reproduzível, migrar em incrementos reversíveis, verificar regressões e custos, documentar exceções e rollback. Medir RAM, CPU, latência, I/O, energia e tamanho dos artefatos conforme relevância, sem prometer ganhos não medidos. Preservar dados, autenticação, licenças, regras de negócio, histórico, integrações, fluxo de branches e políticas de publicação já aprovadas. Sem deploy, novas dependências ou alteração de infraestrutura por efeito deste registro.

### Aplicação ao Gênesis OS
Continuar a evolução do kernel e componentes próprios para Rust no_std: memória, escalonamento, IPC, drivers e serviços de sistema conforme dependências e maturidade. Manter Assembly/C necessários a boot, ABI e hardware até substituições equivalentes e validadas; preservar fronteiras unsafe pequenas e auditáveis. Medir boot, RAM, latência, I/O e estabilidade; validar QEMU/serial e hardware quando disponível. Preservar independência em relação a Íris e as regras atuais de build e homologação.


## Fluxo de trabalho incremental aprovado — 31/12/2026
Antes de iniciar a tarefa, consultar [docs/ENGENHARIA-E-OTIMIZACAO.md](docs/ENGENHARIA-E-OTIMIZACAO.md), seção **Fluxo operacional incremental para agentes**, incluindo a aplicação específica deste repositório. Trabalhar em cópia isolada por agente, preservar lockfile e separar caches/targets graváveis; aproveitar feedback rápido e testes afetados durante edição. O coordenador atribui a próxima tarefa quando cada agente entrega, sem aguardar um lote, evitando sobreposição. Teste direcionado ou zero testes nunca equivale a aprovação. Antes de integrar, executar a suíte completa aplicável, revisar segurança defensiva e validar o produto real conforme plataforma (Chrome para web, janela/boot para desktop/jogo/kernel), com evidências e rollback. Não reduzir critérios, trocar linguagem, disparar CI/deploy ou retomar projeto pausado por esta diretriz; prevalecem as regras de autorização e branches já existentes.
