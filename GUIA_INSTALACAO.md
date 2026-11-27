# VozPro – como obter o VST3 pronto (sem instalar compilador)

O GitHub compila o plugin para você, de graça, em Windows e macOS.

## 1. Subir o projeto
1. Crie uma conta em https://github.com (se ainda não tiver).
2. Clique em **New repository**, dê o nome `VozPro`, deixe **Public** (compilação grátis e ilimitada) e crie.
3. Clique em **uploading an existing file** e arraste **todo o conteúdo** da pasta `VozPro`
   (inclusive a pasta oculta `.github`, as pastas `Source` e `installers`, e o `CMakeLists.txt`).
   Dica: se a pasta `.github` não aparecer no seu explorador, ative "Mostrar itens ocultos".
4. Clique em **Commit changes**.

## 2. Compilar
1. Abra a aba **Actions** do repositório.
2. Escolha **Compilar VozPro** e clique em **Run workflow**.
3. Aguarde de 5 a 15 minutos (a primeira vez baixa o JUCE).
4. Quando ficar verde, abra a execução e baixe, em **Artifacts**, o arquivo `VozPro-Windows` ou `VozPro-macOS`.

## 3. Instalar
**Windows:** extraia o zip, clique com o botão direito em `instalar_windows.bat` → *Executar como administrador*.
Isso copia `VozPro.vst3` para `C:\Program Files\Common Files\VST3`.

**macOS:** extraia o zip, abra o Terminal na pasta e rode `bash instalar_mac.command`.
(O plugin não é assinado pela Apple; o script faz a assinatura local necessária.)

## 4. Usar
Abra a DAW (Reaper, FL Studio, Ableton, Cubase...), faça um novo escaneamento de plugins
e procure por **VozPro** na pasta de efeitos. Coloque-o em uma faixa de voz.
O `VozPro.exe` / `VozPro.app` é a versão Standalone, para testar sem DAW.

## Se a compilação falhar
Abra a execução com erro (ícone vermelho), copie as últimas linhas do log e envie para o Claude corrigir.
