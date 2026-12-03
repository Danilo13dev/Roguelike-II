# Instalação e configuração da Raylib

Este guia apresenta os procedimentos necessários para instalar, configurar, compilar e executar projetos em C++ utilizando a biblioteca Raylib nos sistemas operacionais Windows e macOS.

## 1. Pré-requisitos

- Compilador C/C++;
- Biblioteca Raylib;
- Code::Blocks, Visual Studio Code ou outro editor de código;
- Terminal ou prompt de comando.

## 2. Instalação no Windows

### 2.1. Instalar a Raylib

1. Acesse https://www.raylib.com/
2. Baixe o instalador para Windows:
   https://raysan5.itch.io/raylib
3. Execute o instalador.
4. Instale preferencialmente no diretório C:\raylib.

### 2.2. Configurar as variáveis de ambiente

1. Pesquise por "Editar as variáveis de ambiente do sistema".
2. Clique em "Variáveis de Ambiente".
3. Selecione a variável Path.
4. Clique em Editar e depois em Novo.
5. Adicione o caminho do compilador:

   C:\raylib\w64devkit\bin

6. Salve as alterações e reinicie o terminal.
7. Verifique a instalação executando:

   g++ --version

### 2.3. Configurar o Code::Blocks

1. Abra o Code::Blocks.
2. Acesse Settings > Compiler.
3. Em Search directories > Compiler, adicione:

   C:\raylib\raylib\src

4. Em Search directories > Linker, adicione o diretório
   que contém o arquivo libraylib.a.

5. Em Linker settings > Link libraries, adicione:

   - raylib
   - opengl32
   - gdi32
   - winmm

6. Salve as configurações.
7. Abra o projeto e clique em Build and Run (F9).

### 2.4. Compilar pelo terminal

Abra o terminal na pasta do projeto e execute:

g++ main.cpp -o jogo.exe -I"C:/raylib/raylib/src" -L"C:/raylib/raylib/src" -lraylib -lopengl32 -lgdi32 -lwinmm

Para executar o jogo no PowerShell:

.\jogo.exe

## 3. Instalação no macOS

Este procedimento é compatível com computadores Mac
com processadores Intel e Apple Silicon.

### 3.1. Instalar o compilador

Abra o terminal e execute:

xcode-select --install

Após finalizar a instalação, verifique o compilador:

clang++ --version

### 3.2. Instalar o Homebrew

Caso ainda não tenha o Homebrew instalado, execute:

/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"

Siga as instruções apresentadas no terminal para
finalizar a instalação e configurar o PATH.

Verifique a instalação:

brew --version

### 3.3. Instalar a Raylib

Execute os seguintes comandos:

brew install raylib

brew install pkg-config

Verifique se a biblioteca foi instalada corretamente:

brew list --versions raylib

### 3.4. Compilar o projeto

Acesse a pasta do projeto:

cd caminho/do/projeto

Compile o código utilizando o seguinte comando:

clang++ main.cpp -o jogo $(pkg-config --cflags --libs raylib)

Caso seja necessário vincular os frameworks manualmente,
utilize:

clang++ main.cpp -o jogo \
-I"$(brew --prefix raylib)/include" \
-L"$(brew --prefix raylib)/lib" \
-lraylib \
-framework OpenGL \
-framework Cocoa \
-framework IOKit \
-framework CoreVideo

### 3.5. Executar o projeto

Após a compilação, execute:

./jogo

## 4. Testar a instalação

Para verificar se a Raylib está funcionando corretamente,
crie um arquivo main.cpp com o seguinte código:

#include "raylib.h"

int main()
{
    InitWindow(800, 600, "Teste Raylib");

    SetTargetFPS(60);

    while (!WindowShouldClose())
    {
        BeginDrawing();

        ClearBackground(RAYWHITE);

        DrawText("Raylib instalada com sucesso!",
                 100, 280, 30, DARKGREEN);

        EndDrawing();
    }

    CloseWindow();

    return 0;
}

Compile e execute o código. Caso uma janela seja aberta
com a mensagem "Raylib instalada com sucesso!", a
biblioteca está funcionando corretamente.

## 5. Possíveis erros e soluções

- raylib.h: No such file or directory
  Verifique o caminho dos arquivos da biblioteca.

- cannot find -lraylib
  Verifique o diretório da biblioteca compilada.

- g++ is not recognized
  Verifique as variáveis de ambiente do Windows.

- brew: command not found
  Verifique a instalação e configuração do Homebrew.

- undefined reference
  Verifique as bibliotecas vinculadas ao projeto.

- Permission denied
  No macOS, caso falte permissão de execução, utilize:
  chmod +x jogo

- raylib.dll was not found
  Caso utilize a biblioteca dinâmica, coloque o arquivo
  raylib.dll na mesma pasta do executável.

## 6. Observações

- Os caminhos de instalação podem variar conforme
  a versão da Raylib e o sistema operacional.

- O compilador deve ser compatível com a arquitetura
  da biblioteca instalada.

- Caso o projeto possua outros arquivos .cpp, eles
  também deverão ser incluídos na compilação.

- Execute o jogo a partir da pasta principal do projeto
  para evitar problemas no carregamento de imagens,
  fontes, músicas e outros recursos.

- Os comandos apresentados são exemplos de configuração
  e não foram testados diretamente neste ambiente.

## 7. Links úteis

Site oficial da Raylib:
https://www.raylib.com/

Repositório oficial:
https://github.com/raysan5/raylib

Documentação para Windows:
https://github.com/raysan5/raylib/wiki/Working-on-Windows

Documentação para macOS:
https://github.com/raysan5/raylib/wiki/Working-on-macOS

Funções da Raylib:
https://www.raylib.com/cheatsheet/cheatsheet.html

Homebrew:
https://brew.sh/

Code::Blocks:
https://www.codeblocks.org/
