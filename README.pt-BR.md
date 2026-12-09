<div align="center">

# Dragon Ball Z: Infinite World

**Versão nativa para as duas telas do AYN Thor, feita primeiro no macOS.**

[English](README.md) · **Português**

</div>

> [!IMPORTANT]
> **Em desenvolvimento.** As lutas rodam no macOS e em um AYN Thor virtual, com o seu próprio disco. Falta o Thor de verdade.

## 🎯 Objetivo

Ter o jogo funcionando **primeiro no macOS** e depois no **Android, feito para as duas telas do AYN Thor**. Sem emulador.

| Etapa | Situação |
|:--|:--|
| 1. Compilar no macOS (Apple Silicon) | 🟢 Pronto |
| 2. Tela de baixo, com a arte do próprio jogo | 🟢 Pronto; testado no macOS |
| 3. Jogar no macOS | 🟡 As lutas funcionam; falta testar controle e os outros modos |
| 4. App de Android, testado em um Thor virtual | 🟢 Pronto |
| 5. Jogar em um AYN Thor de verdade | ⚪ Próxima |

## 📱 A tela de baixo

Só o Thor usa: no Mac o jogo é uma janela só. As imagens vêm do seu próprio disco.

| Botão | O que mostra |
|:--|:--|
| **Home** | Pausa e quatro hacks: encher vida e ki, velocidade, parar o tempo, liberar tudo |
| **Skills** | As cápsulas dos dois lutadores, lado a lado, e os botões de cada uma |
| **Combos** | Os combos do jogador 1, botão por botão |

As listas do próprio jogo mostram os mesmos botões □ △ ○ ✕ no lugar das letras.

## ▶️ Testar no Mac

1. Instale as ferramentas: `brew install cmake ninja sdl3`
2. Adicione a biblioteca gráfica: veja as [notas do macOS](docs/MACOS.md) (em inglês).
3. Coloque a sua cópia **americana** do jogo (SLUS-21842), em `.iso`, na pasta [disc](disc).
4. Compile e jogue:

```bash
./build-mac.sh
```

**F** deixa em tela cheia. Para ver também a tela de baixo do Thor, coloque `--thor` depois do disco:

```bash
./build-mac.sh disc/game.iso --thor
```

No Thor: veja as [notas do Android](docs/ANDROID.md) (em inglês).

Os controles estão no [README em inglês](README.md).

## 💯 Jogo completo, 100%

**Unlock all** libera tudo de uma vez: personagens, habilidades, cenários, roupas, o Fighter's Road, a história inteira (30/30) e 9.999.999 de Zenni.

| Onde | Como |
|:--|:--|
| **AYN Thor** | Na tela de baixo, em **Home**: toque duas vezes em **Unlock all** |
| **macOS** | Segure **SELECT** (Backspace no teclado), escolha **Unlock all** e aperte ✕ (K) duas vezes |

A tela se atualiza sozinha. Na história, ela volta para o título: escolha **Continue**, pois **New Story** recomeça do zero. Durante uma luta, vale quando ela acabar.

> [!WARNING]
> Não dá para desfazer. Salve o jogo (Options → Save/Load) para guardar.

## 🙏 Créditos e licença

Baseado no **[port de PS Vita](https://github.com/arielxflores/DBZ-Infinite-World-Vita) de [arielxflores](https://github.com/arielxflores)**. Licença [AGPL-3.0](LICENSE): quem receber o app também precisa receber o código.

Dragon Ball Z: Infinite World pertence aos seus donos. **Nenhum arquivo do jogo está incluído.**
