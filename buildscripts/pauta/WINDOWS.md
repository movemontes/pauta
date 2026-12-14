# Pauta para Windows: guia para a sessão que vai fazer

Escrito em 27/11/2026, quando a versão do Mac era a 1.0.9 (commit 0ea5fb52). Atualizado em 29/11/2026 para a 1.1.1.

## Como está agora (29/11/2026)
- A branch **`windows`** no GitHub tem o trabalho do Windows: o workflow `.github/workflows/pauta_windows.yml`, o instalador `.msi`, os ícones `.ico` e os ajustes de caminhos. A última compilação na nuvem deu certo (28/11).
- Em 29/11 a **1.1.1 do Mac foi juntada na `windows`**, então ela já tem tudo o que o Mac tem:
  - **1.1:** cifra com divisões (modelo "Chord Chart", botões Cifra / Partitura e Notas / Ritmo) e a Gravação (ouvir a gravação da música enquanto escreve);
  - **1.1.1:** dicas da Colcheia para esses recursos.
- A leitura de áudio da Gravação no Windows (item 11) foi escrita com o Media Foundation, mas **só foi testada a compilação na nuvem**. Falta testar de verdade no laptop.
- **Antes de mexer**, rode `git pull` na branch `windows`.

## Para manter o Windows igual ao Mac
A versão do Mac anda na branch `main` (no Mac, `pauta`). Depois de cada versão nova do Mac:
1. Junte a `main` na `windows`: `git checkout windows && git pull && git merge origin/main`.
2. Envie com `git push origin windows`. O push já dispara a compilação na nuvem (1h a 2h).
3. Teste o instalador no laptop e ponha o `Pauta-windows.msi` na mesma versão do GitHub, ao lado do `Pauta-mac.dmg` (com o OK do dono).

Tudo o que for só do Windows fica na `windows`. Código que serve para os dois sistemas vai para a `main`, pelo Mac.

## Se você está no laptop Windows do dono
- O dono está nesse laptop e pode testar o Pauta ali mesmo.
- Os caminhos `/Volumes/Dados/...` deste guia ficam no Mac do dono. No Windows eles não existem.
- Clone https://github.com/movemontes/pauta (branch `main`) numa pasta sem espaços nem parênteses, por exemplo `C:\pauta\src`. Pergunte ao dono em qual disco.
- No Windows, os envios vão para `origin main`. A conta do dono no GitHub precisa estar ligada no `gh` (`gh auth login`). Quem faz o login é o dono.
- O que fica fora do Git e você **não** recebe pelo clone:
  - as fontes Clash Grotesk: pergunte ao dono, veja o item 2 abaixo;
  - o som GeneralUser GS: baixe da fonte oficial, com o OK do dono;
  - o FFmpeg pequeno e o denigma: compile ou baixe no Windows.
- **Duas formas de compilar** (deixe o dono escolher, vendo o espaço livre e a força do laptop):
  1. **No próprio laptop:** precisa do Visual Studio 2022 Build Tools (C++), do Qt 6.10.2 msvc2022_64 (via `aqtinstall`), de CMake e Ninja. São uns 15 a 25 GB e a primeira compilação leva horas. Use poucos processos em paralelo para não travar o laptop. Peça o OK antes de cada download.
  2. **Na nuvem do GitHub** (GitHub Actions), usando o laptop só para testar o instalador. Veja "Onde compilar" abaixo.
- As regras do disco Dados e do `build_seguro.sh` são do Mac. No Windows, combine com o dono onde guardar os arquivos.

## O que é o Pauta
- Programa de partitura grátis, derivado do MuseScore Studio 4.7.7 (GPL-3.0).
- Código no Mac do dono: `/Volumes/Dados/PautaCodigo/src`, branch `pauta`.
- Repositório público: github.com/movemontes/pauta. No Mac, o envio é `git push github pauta:main`.
- Site: pasta `docs/`, publicado em https://movemontes.github.io/pauta/.
- Versão do Pauta: `PAUTA_VERSION` em `version.cmake`. Não mexa na `MUSE_APP_VERSION`, que vai dentro dos arquivos de partitura.
- Como compilar no Mac: `buildscripts/pauta/COMPILAR.md` e `buildscripts/pauta/make_dmg.sh`.

## Regras do dono (valem também aqui)
- O dono é o Mateus (movemontes). Responda em português simples e use pronomes neutros. O dono não é programador e decide vendo: mande prints e mostre as opções cedo.
- Diga com clareza o que foi testado e o que não foi.
- Commit, push, publicar versão e mudar o site: só com o OK do dono.
- Autor dos commits: `-c user.name="movemontes" -c user.email="361244903+movemontes@users.noreply.github.com"`. Termine a mensagem com `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.
- Nunca use o nome, o logo ou a marca MuseScore dentro do app. Mencionar a origem no README e no site pode.
- Nunca apague arquivos do dono: mande para a Lixeira (`~/.Trash`).
- Tudo o que for gerado fica no disco Dados. No Mac, compile só com `/Volumes/Dados/PautaCodigo/build_seguro.sh build 3`: muitos processos já travaram o Mac.
- Não mexa na pasta do Treco; ler pode.
- Nada de ícone na barra de menus.
- Fontes Clash Grotesk: a licença deixa ir dentro do app, mas não num repositório público. Ficam fora do Git, em `/Volumes/Dados/PautaCodigo/fontes-privadas`.

## Onde compilar
O Mac não compila para Windows: o MuseScore no Windows precisa do Visual Studio (MSVC). Ou se compila num Windows (o laptop), ou na nuvem.

**Caminho recomendado: GitHub Actions**, com uma máquina Windows na nuvem do GitHub.
- O repositório é público, então os minutos são grátis.
- O Actions já está ligado nele.
- Já existe `.github/workflows/build_windows.yml`, vindo do MuseScore, mas ele depende de segredos deles (Sentry, Transifex, assinatura na AWS, servidor OSUOSL). Por isso não serve como está.
- Crie um workflow próprio e enxuto, por exemplo `.github/workflows/pauta_windows.yml`:
  - roda só quando alguém manda rodar (`workflow_dispatch`);
  - usa o `runs-on: windows-2025` e reaproveita `buildscripts/ci/windows/setup.bat`, `build.bat` e `package.bat` como base;
  - entrega o instalador como artefato da execução.
- As mesmas opções de CMake do Mac: `MUSE_MODULE_CLOUD=OFF`, `MUSE_MODULE_MUSESAMPLER=OFF`, `MUSE_MODULE_LEARN=OFF`, `MUSE_MODULE_DIAGNOSTICS_CRASHPAD_CLIENT=OFF`, `MUSE_MODULE_VST=ON`, `MUSE_APP_BUILD_MODE=release`, Qt 6.10.2. Confira em `COMPILAR.md`.
- Atenção: o push que cria o workflow precisa do OK do dono, e cada execução leva tempo (mais de 1 hora no MuseScore original). Use o Monitor/`gh run watch` em segundo plano, sem ficar consultando a cada pouco.

**Testar:** o dono tem um laptop Windows. Teste lá: abrir, criar partitura pelos modelos, tocar, exportar PDF, vídeo e MusicXML, abrir um arquivo do Finale e a atualização automática. Mostre prints ao dono.

Da 1.1 e 1.1.1, teste também:
- criar pelo modelo **Cifra com divisões** (a Colcheia deve aparecer com uma dica);
- selecionar compassos e apertar **Cifra / Partitura** e **Notas / Ritmo**;
- a **Gravação** (item 11);
- o texto dos botões e das dicas em português.

## O que hoje só funciona no Mac (precisa de versão Windows)
Caminhos relativos ao executável. No Mac é `Pauta.app/Contents/MacOS/Pauta`; no Windows, `bin/Pauta.exe`, com os dados em `share/` ao lado. O original já usa `../Resources` no Mac e outro lugar no Windows (veja `globalconfiguration.cpp:75`). Siga esse mesmo padrão.

1. **Atualização automática.** `src/appshell/internal/applicationactioncontroller.cpp`, função `quit`, perto da linha 318. No Mac, um script `sh` monta o .dmg e troca o app. No Windows o código cai em `openUrl(installer)`, que só abre o instalador. É aceitável, mas o melhor é rodar o .msi em modo silencioso depois de fechar.
   - O atualizador escolhe o arquivo da versão pela extensão (`appupdateservice.cpp`, função `platformFileSuffix`: Windows = `msi`). Então basta pôr um `Pauta-windows.msi` na mesma versão do GitHub, ao lado do `Pauta-mac.dmg`. O nome fixo deixa o link "latest/download" do site funcionando.
2. **Fontes Clash Grotesk.** `src/framework/ui/internal/uiconfiguration.cpp:658` procura em `../Resources/fonts/`.
   - Elas não podem ir para o repositório. Sem elas, o app usa a Archivo, que funciona.
   - Pergunte ao dono se quer pôr as fontes como segredo do GitHub (por exemplo em base64) ou se aceita a Archivo no Windows.
3. **Som GeneralUser GS.** `src/framework/audio/engine/internal/audioengineconfiguration.cpp:116` procura `../Resources/sound/`. O arquivo .sf2 (32 MB) fica fora do Git, em `/Volumes/Dados/PautaCodigo/downloads/GeneralUser-GS`. A licença permite distribuir: o workflow pode baixar da fonte oficial.
4. **Modelos novos e passeio inicial.** `newscoremodel.cpp:54` e `pautatourmodel.cpp:53` usam `../Resources/templates`.
5. **FFmpeg dentro do app (exportar vídeo).** `src/framework/media/internal/ffmpegutils.cpp:62` procura `../Frameworks/ffmpeg`. No Windows, ponha as DLLs ao lado do .exe ou numa subpasta. O script `buildscripts/pauta/build_ffmpeg.sh` é só para Mac; no Windows dá para usar um FFmpeg LGPL pronto, com a licença junto.
6. **Denigma (abrir arquivos do Finale).** `src/project/internal/projectactionscontroller.cpp:176` chama `applicationDirPath() + "/denigma"`. No Windows precisa ser `denigma.exe`, compilado no workflow a partir do código (MIT, github.com/rpatters1/denigma, v3.1).
7. **MIDI.** O aquecimento rápido do MIDI na abertura é só do Mac (`midimodule.cpp`, `Q_OS_MACOS`). O Windows usa as portas originais e não precisa de mudança.
8. **Ícone.** A fonte de verdade é o `.icns` do Mac (`share/icons/AppIcon/PautaAppIcon.icns` e `PautaDocIcon.icns`, a Colcheia). Toda vez que o ícone do Mac mudar, rode `python buildscripts/pauta/make_windows_images.py`: ele refaz os `.ico`, o ícone das janelas de diálogo (`PautaAppIcon_96.png`, usado em `src/app/app.qrc`) e as imagens do instalador. Não gere a partir de PNGs antigos: em 14/12/2026 o Windows ainda saía com o "P" azul porque os `_1024.png` estavam desatualizados.
9. **Atalhos.** `shortcuts.xml` (Windows) já recebeu as mudanças do Pauta junto com o do Mac. Confira mesmo assim.
10. **Assinatura.** No Mac a assinatura é ad-hoc. No Windows, sem certificado, o SmartScreen mostra "O Windows protegeu o computador": avise no site como passar por esse aviso.

11. **Gravação para ouvir enquanto escreve** (Pauta 1.1). `src/framework/audio/engine/internal/pautareferenceaudio_decode.cpp` lê o áudio com o decodificador do próprio sistema: AudioToolbox no Mac e Media Foundation no Windows (`pautaDecodeWithMediaFoundation`: lê em float, converte para estéreo e para a taxa do app). O resto (sincronia, mais lento sem mudar o tom) é igual em todos os sistemas.
   - **Já feito, falta testar no laptop:** no Pauta, clique em **Gravação**, escolha um mp3 e um m4a, dê play e veja se toca junto com a partitura. Veja também no modo Estudar, com a velocidade mais baixa.
   - Se não abrir, o aviso na tela mostra o motivo ("cannot open", "cannot convert"...).

## Depois que o Windows funcionar
- No site (`docs/index.html` e `docs/en/index.html`): o botão de download, os requisitos e a tabela de comparação, que hoje fala em "Atualização no Mac".
- No README (`README.md` e `README.en.md`).
- O texto de cada versão segue o padrão com os blocos `<!-- pt -->` e `<!-- /pt -->`; veja as versões anteriores no GitHub.
- Faça a primeira versão Windows como "pré-lançamento" até o dono testar.

## Ajudas de teste que já existem (variáveis de ambiente, para todos os sistemas)
- `PAUTA_DEBUG_FAKE_VERSION=1.0.7`: o app acha que é a 1.0.7 e oferece a atualização.
- `PAUTA_DEBUG_UPDATE_ACCEPT=1`: aceita a atualização sem clique, baixa e fecha.
- `PAUTA_DEBUG_BENCH=<arquivo.tsv>`: mede o tempo das edições. Veja `pautabenchmark.cpp`.
- `PAUTA_DEBUG_PALETTE_TYPE`, `PAUTA_DEBUG_ACTION`, `PAUTA_DEBUG_OPEN_STUDY` e outros: procure `PAUTA_DEBUG` no código.
