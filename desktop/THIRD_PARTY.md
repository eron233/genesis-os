# Proveniência dos componentes importados

Importação parcial, sem executáveis, sem dependências Win32 e sem instalação. Os textos de licença originais estão em `licenses/`. As revisões abaixo são fixadas para reprodução; preservar os avisos ao redistribuir. A licença indicada pela API para WinRust é Apache-2.0; ambos os textos de licença presentes na raiz upstream foram preservados. Não se presume licença para ativos ou dependências não importados.

| Origem | Revisão | Arquivo original | Alteração |
|---|---|---|---|
| [RustWTM](https://github.com/RustWTM/RustWTM) | 3b6cd3ef3e285586fe77a180fd9cbe9abe10edd9 | crates/wtm-policy/src/glob.rs | Importação de alloc::vec::Vec; filtros e testes originais |
| [rexplorer](https://github.com/CodingDiego/rexplorer) | 33ef6f39c599ad3c3e4e07935eba67d8c213c18e | crates/core/src/fuzzy.rs | Apenas score/rank e seus testes; removido Recent e acesso a std; reescrito let-chain para Rust 1.85 |
| [WinRust](https://github.com/Lemxy/WinRust) | 815effb09437627b216fdfeb3903011d03a63489 | plugins/photoview/src/cache.rs | Imports de alloc; cache e testes originais |

Nenhuma interface gráfica, binário, marca visual, registro do Windows, serviço de instalação, integração externa ou política de controle de processos foi importada. Revisar cada novo arquivo e suas dependências antes de ampliar a integração.

Segunda etapa: ranking do rexplorer adaptado adicionalmente para limitar entradas a 4096 bytes, consultas a 256 bytes e resultados a 256; desempate por texto e destino. Modelos explorer, processes e launcher são novos e reutilizam os algoritmos já atribuídos.
