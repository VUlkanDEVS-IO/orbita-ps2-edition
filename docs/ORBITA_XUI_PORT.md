# DARKZ: adaptação da XUI do Orbita para PS2

## Base de autoria

O modelo da tela inicial é adaptado da XUI do projeto Orbita, de Sergio Lima
(`sergiolimasks`): https://github.com/Ruanzinh/orbita

A implementação original está em `app/h264play/source/ui/` e documentada em
`app/h264play/MENU-UI.md`. A camada de catálogo/capas está em
`app/h264play/source/catalog/`, documentada em `app/h264play/CATALOG-COVERS.md`.

O projeto upstream está sob GPL-3.0. DARKZ também está sob GPL-3.0. Esta
implementação substitui o framebuffer Xenos por GSKit/PS2 e não tenta executar
o código de hardware do Xbox 360.

## Elementos adaptados

- cabeçalho da marca e estado de conexão;
- hero de destaque com arte do jogo selecionado;
- fileira horizontal de capas;
- foco ampliado no item ativo;
- área de atalhos/instruções inferior.

## Pipeline de capas

`tools/fetch_covers.py` baixa artes públicas durante o GitHub Actions, reduz
a resolução e converte os pixels para o formato CT16 do Graphics Synthesizer.
Os recursos gerados entram no ELF, sem depender de arquivos externos na pasta
do OPL.

Isso significa que as capas são atualizadas quando uma nova build é feita.
Ainda não é sincronização dinâmica no PS2: o cliente não possui TLS validado
nem acesso a um catálogo Xbox autenticado nesta etapa. O catálogo real exige
autorização oficial, endpoints suportados e validação de elegibilidade por
conta/região.

## Testes necessários

- compilar o ELF e confirmar o tipo MIPS EE;
- testar no PS2 Slim pela mesma unidade OPL;
- verificar proporção, cores e memória de textura na TV;
- validar a rede física separadamente antes de habilitar downloads no console.

A conclusão do GitHub Actions comprova apenas compilação e empacotamento.
