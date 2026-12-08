<div align="center">

# Dragon Ball Z: Infinite World

**Versão nativa para as duas telas do AYN Thor, feita primeiro no macOS.**

[English](README.md) · **Português**

</div>

> [!IMPORTANT]
> **Em desenvolvimento.** As lutas já rodam no macOS, com o seu próprio disco. O app de Android para o Thor é o próximo passo.

## 🎯 Objetivo

Ter o jogo funcionando **primeiro no macOS** e depois no **Android, feito para as duas telas do AYN Thor**. Sem emulador.

| Etapa | Situação |
|:--|:--|
| 1. Compilar no macOS (Apple Silicon) | 🟢 Pronto |
| 2. Tela de baixo, com a arte do próprio jogo | 🟢 Pronto; testado no macOS |
| 3. Jogar no macOS | 🟡 As lutas funcionam; falta testar controle, salvamento e os outros modos |
| 4. App de Android, testado em um Thor virtual | ⚪ Próxima |
| 5. Jogar em um AYN Thor de verdade | ⚪ Última |

## 📱 A tela de baixo

Só o Thor usa: no Mac o jogo é uma janela só. As imagens vêm do seu próprio disco.

| Botão | O que mostra |
|:--|:--|
| **Fight** | Os dois lutadores, com vida, ki e relógio no topo |
| **Skills** | As cápsulas de cada lutador: o que fazem e como usar |
| **Combos** | Os combos de cada lutador, botão por botão |
| **Extras** | Opções por toque |
| **Pause** | Pausa e continua a luta |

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

Os controles estão no [README em inglês](README.md).

## 🙏 Créditos e licença

Baseado no **[port de PS Vita](https://github.com/arielxflores/DBZ-Infinite-World-Vita) de [arielxflores](https://github.com/arielxflores)**. Licença [AGPL-3.0](LICENSE): quem receber o app também precisa receber o código.

Dragon Ball Z: Infinite World pertence aos seus donos. **Nenhum arquivo do jogo está incluído.**
