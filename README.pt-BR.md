<div align="center">

# Dragon Ball Z: Infinite World

**Versão nativa para as duas telas do AYN Thor, feita primeiro no macOS.**

[English](README.md) · **Português**

</div>

> [!IMPORTANT]
> **Em desenvolvimento, ainda não dá para jogar.** O app de macOS compila e abre as duas telas, mas o jogo em si ainda não rodou: para isso falta o disco.

## 🎯 Objetivo

Ter o jogo funcionando **primeiro no macOS** e depois no **Android, feito para as duas telas do AYN Thor**. Sem emulador.

| Etapa | Situação |
|:--|:--|
| 1. Compilar no macOS (Apple Silicon) | 🟢 Pronto |
| 2. Duas telas nas resoluções do Thor, som e controle | 🟡 Feito; som e controle ainda serão testados no jogo |
| 3. Gerar o código do jogo a partir do disco e jogar no macOS | ⚪ Esperando o disco |
| 4. App de Android, testado em um Thor virtual | ⚪ Próxima |
| 5. Jogar em um AYN Thor de verdade | ⚪ Última |

## ▶️ Testar no Mac

1. Instale as ferramentas: `brew install cmake ninja sdl3`
2. Adicione a biblioteca gráfica: veja as [notas do macOS](docs/MACOS.md) (em inglês).
3. Coloque a sua cópia **americana** do jogo (SLUS-21842), em `.iso`, na pasta [disc](disc).
4. Compile e jogue:

```bash
./build-mac.sh
```

Ainda sem o disco? Veja só as duas telas:

```bash
./build-mac.sh --preview
```

Os controles e imagens estão no [README em inglês](README.md).

## 🙏 Créditos e licença

Baseado no **[port de PS Vita](https://github.com/arielxflores/DBZ-Infinite-World-Vita) de [arielxflores](https://github.com/arielxflores)**. Licença [AGPL-3.0](LICENSE): quem receber o app também precisa receber o código.

Dragon Ball Z: Infinite World pertence aos seus donos. **Nenhum arquivo do jogo está incluído.**
