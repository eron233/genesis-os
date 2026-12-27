# Engenharia de Desempenho Extremo

**Registro de pesquisa — 27/12/2026.** Referências discutidas com Eron a partir de seis vídeos analisados em uma conversa do ChatGPT. Este documento é backlog técnico, não comprovação de implementação, alteração de arquitetura aprovada ou autorização de deploy. Avaliar ganhos reais antes de integrar; manter a linguagem e as fronteiras atuais do projeto.

## Base compartilhada

| Técnica | Aplicação e condições |
|---|---|
| Perfil de CPU, RAM, I/O e rede | Medir primeiro, distinguir gargalo de infraestrutura, alocação, consultas e processamento; registrar cenários, versões e métricas. |
| Reutilização de memória / buffer pooling | Evitar alocações repetidas e reduzir pressão de memória; limites e limpeza correta, sem retenção de dados entre usuários. |
| Zero-copy | Reduzir cópias quando ownership, lifetime e interfaces permitirem; nunca relaxar isolamento para evitar cópia. |
| Batching e concorrência | Agrupar operações/consultas e reaproveitar conexões, controlar filas e backpressure; não perder ordenação, consistência ou responsividade. |
| io_uring e multishot I/O | Referência específica de Linux/kernel e runtime compatível; não é API portátil do Windows, WASM ou Workers. Avaliar apenas onde existe controle do host. |
| PGO | Compilação orientada por perfil de uso real; comparar build normal e otimizado na mesma carga. |
| B-tree/índices e banco embutido | Estudar caminhos de acesso especializados, índices, planos de consulta e custo de round trips. Não trocar o banco por SQLite sem requisitos de concorrência, durabilidade e autorização. |
| Métodos formais (Lean 4) | Especificar modelo, contratos, invariantes e equivalência da otimização; manter Rust/runtime existente. Provas são sobre o modelo, complementadas por testes de integração. |
| Micro-redes neurais | Classificadores/regressores pequenos em casos comprovados; comparar baseline determinística/estatística, medir erro, tempo e memória, evitar coleta desnecessária de dados. |
| Segurança da autenticação | Se houver senha própria, avaliar Argon2id com salt individual e custo calibrado; bcrypt legado apenas quando adequado. SHA-256 isolado não basta para senha. Se o provedor é gerenciado, preservar suas garantias e evitar armazenar senha em duplicidade. |
| Qualidade gráfica eficiente | Quando pertinente, ruído procedural, normal maps, rugosidade, oclusão ambiente, iluminação do céu, sombras suaves, partículas, volumetria, motion blur opcional e color grading; LOD/culling, instancing, atlas de texturas, resolução dinâmica e shaders medidos. Não exigir fotorrealismo nem sacrificar acessibilidade. |

## Referências originais e limites
- [Twelve-dollar server challenge](https://github.com/arjaythedev/twelve-dollar-server-challenge) e [ranking](https://benchmarks.arjaythedev.com/12-dollar-server).
- [Multicore/PostgreSQL challenge](https://github.com/arjaythedev/multicore-server-challenge) e [million-users challenge](https://github.com/arjaythedev/million-users-challenge).
- [Exemplo Lean 4](https://github.com/arjaythedev/twelve-dollar-server-challenge/tree/main/submissions/lean-derive-hargup).
- [OWASP Password Storage Cheat Sheet](https://cheatsheetseries.owasp.org/cheatsheets/Password_Storage_Cheat_Sheet.html).

Na análise original, o desafio de 1 vCPU/2 GB/SQLite reportou a implementação Rust com 310 mil usuários virtuais, cerca de 29.284 requisições/s e 1.114 MB de RAM. São números do benchmark relatado, não medições independentes neste projeto; usuários virtuais com pausas não equivalem a jogadores ativos, pedidos ou leitores reais. A rede neural XOR foi reproduzida no exemplo do vídeo, não demonstra IA de produção. Um Reel do Instagram não ficou acessível; não atribuir conteúdo não inspecionado a ele. Verificar licença, manutenção, compatibilidade e fontes antes de copiar qualquer código.

## Método de validação

1. Estabelecer baseline e carga representativa em ambiente isolado, dados fictícios e mesma máquina/versão.
2. Identificar o gargalo com evidência; implementar uma mudança pequena por vez e preservar alternativa/reversão.
3. Comparar latência p50/p95/p99, throughput, memória completa, CPU, fila, custo e erros conforme a natureza do projeto; registrar configuração, número de rodadas e variabilidade.
4. Confirmar equivalência funcional, autorização, privacidade, acessibilidade e aparência. Testar uso real quando disponível, não apenas compilação.
5. Não promover candidato sem critérios de aceite e revisão. Não iniciar tráfego de carga ou deploy de produção por este registro.

## Aplicação ao Gênesis OS — prioridades

**P0: base do kernel experimental.** O kernel lab x86-64 ainda não tem processos de usuário, filesystem, rede ou drivers gráficos completos. Primeiro provar bootstrap/memória/isolamento e escalonamento; aproveitar as técnicas conforme esses subsistemas existirem, sem prometer que o OS está pronto.
- Medir alocador e páginas, freelists/pools, buffers reutilizáveis, custo de cópias, contenção e overhead de interrupções. Verificação formal para ownership de páginas, mapeamentos sem sobreposição indevida, permissões, isolamento, invariantes de escalonamento e recuperação.
- io_uring/multishot são referências de Linux, não dependência nativa de Gênesis: estudar interfaces assíncronas, filas de submissão/conclusão, batching, backpressure e cancelamento antes de definir API própria. Não copiar pressupostos do ABI Linux.
- PGO somente com toolchain compatível e cargas representativas; evitar otimizar código de bootstrap por benchmark artificial. Motor nativo de download/pacotes: paralelismo adaptativo, retomada, integridade, cache/deduplicação e limites (aria2/apt-fast como referências já registradas).
- Micro-modelos apenas como previsão local de pressão de recursos, comparados a heurísticas, nunca decisor exclusivo de segurança. UI futura: renderização eficiente com modos gráficos configuráveis e acessibilidade; reduzir composição/transparências sem piorar funcionalidade.
- Aceite: QEMU isolado, matriz CPU/RAM, tempo de boot, falhas de alocação, bytes por operação, vazamentos, isolamento; hardware real só depois de suporte comprovado, sem instalar ou mexer em BIOS. Gênesis OS não é o app Íris/JARVIS do outro repositório.
