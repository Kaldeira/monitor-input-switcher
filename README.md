# DDC Monitor

Estava cansado de ter que pegar o controle do monitor para mudar entre o input do meu computador e do PS5, entao eu criei esse aplicativo simples para consultar e enviar comandos para alterar a entrada de vídeo do meu monitor usando DDC/CI e é muito mais rapido do que usar o controle ou os botões dos monitor. 

Com ele, é possível visualizar os monitores detectados, conferir os valores disponíveis no VCP `0x60` e escolher qual entrada será utilizada.

Para ser compativel o monitor precisa ter suporte a DDC/CI via cabo HDMI ou DP, maioria dos monitores modernos tem suporte a esse aplicativo. O aplicativo vai mostrar se o seu monitor tem suporte ou não.

## Como usar

Execute o programa sem parâmetros para escolher o monitor e o valor de forma interativa:

```text
ddc monitor.exe
```

Também é possível informar o monitor e o valor diretamente:

```text
ddc monitor.exe 0 5
```

Nesse exemplo:

- `0` é o índice do monitor;
- `5` é o valor que será gravado no VCP `0x60`.

Valores em hexadecimal também são aceitos:

```text
ddc monitor.exe 1 0x05
```

Assim voce pode criar um bat ou alguma automação com esse aplicativo.

## Requisitos

- Windows
- Monitor compatível com DDC/CI
- DDC/CI habilitado no menu do monitor
- Conexão de vídeo que permita comunicação DDC/CI.

Nem todos os monitores ou adaptadores suportam esse recurso. Os valores disponíveis podem variar de acordo com o fabricante e o modelo do monitor.

## Compilação

O projeto pode ser compilado no Visual Studio na configuração **Release | x64**.

O executável gerado ficará em:

```text
x64\Release\ddc monitor.exe
```

## Licença

Este projeto ainda não possui uma licença definida.

“Este projeto foi inspirado no aplicativo ControlMyMonitor.”
