# Roteiro de testes — PDV do mercadinho

Compile `pdv.c` conforme o README. Cada caso começa em uma nova execução, salvo indicação contrária. Execute as opções do menu com Enter após cada campo.

## Base para os casos 2 a 7

1. Opção **1**: código `101`, nome `Arroz`, preço `5,50`.
2. Opção **2**: código `101`, quantidade `10`.
3. Opção **1**: código `202`, nome `Feijao`, preço `8,00`.
4. Opção **2**: código `202`, quantidade `5`.

## 1. Estado inicial e relatório vazio

- Inicie o programa; selecione **3** e depois **6**.
- Esperado: nenhum produto cadastrado, zero vendas, zero unidades e faturamento de `R$ 0,00`.
- Selecione **0** para sair.

## 2. Cadastro, entrada, listagem e consulta

- Prepare a base; selecione **3**, depois **4** e código `101`.
- Esperado: ambos os produtos listados; a consulta mostra Arroz, preço `R$ 5,50` e estoque `10`. O Feijao possui estoque `5`.
- Tente novo cadastro (**1**) com código `101`.
- Esperado: código duplicado recusado, sem substituir nome, preço ou estoque anteriores.

## 3. Venda com vários itens e troco

- Prepare a base. Opção **5**: código `101`, quantidade `2`; código `202`, quantidade `1`; código `0` para finalizar; pagamento `20,00`.
- Esperado: total `R$ 19,00`, troco `R$ 1,00` e venda concluída.
- Consulte os códigos `101` e `202`: estoques `8` e `4`.
- Relatório (**6**): uma venda, três unidades e faturamento `R$ 19,00`; receitas por produto de `R$ 11,00` e `R$ 8,00`.

## 4. Erro: estoque insuficiente

- Prepare a base. Opção **5**: código `101`, quantidade `11`.
- Esperado: rejeição por estoque insuficiente; disponibilidade informada igual a `10`.
- Informe código `-1` para cancelar. Consulte `101` e abra o relatório.
- Esperado: estoque ainda `10`; nenhuma venda ou receita registrada.

## 5. Erro: código inexistente

- Prepare a base. Tente entrada (**2**) para código `999`, consulta (**4**) para `999` e inclusão em venda (**5**) para `999`.
- Esperado: as três operações recusam o código. Na venda, informe `-1` para cancelar.
- Esperado: catálogo e estoques preservados; relatório permanece zerado.

## 6. Erro: valor pago menor que o total

- Prepare a base. Venda (**5**) de código `101`, quantidade `2`; finalize com código `0` e informe pagamento `5,00`.
- Esperado: total `R$ 11,00`; pagamento recusado, faltando `R$ 6,00`.
- Informe `0` no pagamento para cancelar; consulte `101` e o relatório.
- Esperado: estoque `10`, zero vendas e faturamento `R$ 0,00`.

## 7. Corrigir pagamento sem somar valores insuficientes

- Repita a montagem do caso 6. Informe primeiro `5,00` e depois `12,00`.
- Esperado: o segundo valor representa todo o pagamento; o troco é `R$ 1,00`, e não `R$ 6,00`.
- Estoque final de Arroz: `8`. Relatório: uma venda, duas unidades, `R$ 11,00`.

## 8. Produto repetido e reserva de estoque

- Nova execução: cadastre código `1`, nome `Biscoito`, preço `2,50`; entre com `5` unidades.
- Venda (**5**): código `1`, quantidade `3`; novamente código `1`, quantidade `3`.
- Esperado: segunda inclusão recusada; restam apenas `2` unidades disponíveis para o carrinho.
- Inclua código `1`, quantidade `2`; finalize com `0` e pague `20`.
- Esperado: carrinho agrega cinco unidades; total `R$ 12,50`, troco `R$ 7,50`, estoque zero e uma única venda no relatório.

## 9. Entradas inválidas e centavos

- Experimente texto e opção fora do menu; código zero no cadastro; nome vazio; preço negativo, zero ou com três casas decimais; estoque zero, negativo ou fracionário.
- Esperado: cada campo inválido é solicitado novamente, sem avançar indevidamente para o próximo.
- Cadastre produto de preço `0,10`, receba três unidades e venda as três.
- Pague primeiro `0,29` e depois `0,30`.
- Esperado: falta exatamente `R$ 0,01` na primeira tentativa; a segunda conclui com troco zero. Relatório: três unidades e `R$ 0,30`.

## 10. Relatório acumulado e cancelamento

- Nova execução: cadastre Pao (código `1`) a `2,50`; entre com dez unidades.
- Conclua uma venda de duas unidades pagando `5`, depois outra de uma unidade pagando `10`.
- Monte uma terceira venda de duas unidades e cancele com pagamento `0`.
- Esperado: estoque `7`; duas vendas, três unidades e faturamento `R$ 7,50`. A venda cancelada não aparece no relatório.

## 11. Capacidade e limites numéricos

- O teste automatizado cadastra cem produtos e tenta abrir novo cadastro: a capacidade é recusada sem acesso fora do vetor.
- Ele também tenta aumentar um estoque de `2147483647` unidades e multiplicar um preço que não cabe no total monetário.
- Esperado: rejeições explícitas, sem valores negativos, transbordamento ou alteração do saldo anterior.
- Um nome maior que oitenta bytes deve ser recusado sem contaminar a leitura dos campos seguintes.

## 12. Dados exclusivamente em memória

- Cadastre e abasteça um produto; saia com **0** e abra o programa novamente.
- Selecione **3** e **6**.
- Esperado: catálogo e relatório vazios. Não deve haver arquivos de dados gerados pelo programa.

## Execução automatizada

Depois da compilação:

```sh
python testar.py -v
```

São treze testes isolados, incluindo os erros obrigatórios. O script usa processos reais e diretórios temporários vazios, verificando também a ausência de arquivos criados pelo PDV.
