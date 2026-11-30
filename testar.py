"""Execute depois de compilar o PDV: python testar.py -v."""

import os
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

PROGRAMA = Path(__file__).resolve().parent / ("pdv.exe" if os.name == "nt" else "pdv")


class TestesPDV(unittest.TestCase):
    def executar(self, entradas):
        with tempfile.TemporaryDirectory(prefix="teste-pdv-") as pasta:
            resultado = subprocess.run(
                [str(PROGRAMA)], input="\n".join(map(str, entradas)) + "\n",
                capture_output=True, text=True, encoding="utf-8", cwd=pasta, timeout=3,
            )
            self.assertEqual(resultado.returncode, 0, resultado.stderr)
            self.assertEqual(os.listdir(pasta), [], "O PDV nao pode gravar dados em arquivos.")
            return resultado.stdout

    def estoque_final(self, saida, codigo):
        valores = re.findall(rf"Codigo: {codigo} \| Nome: [^\n]*? \| Estoque: (\d+)", saida)
        self.assertTrue(valores, f"Produto {codigo} nao foi exibido.")
        return int(valores[-1])

    def conferir_relatorio(self, saida, vendas, unidades, faturamento):
        relatorio = saida.rsplit("--- RELATORIO DO DIA (sessao atual) ---", 1)[-1]
        self.assertIn(f"Vendas concluidas: {vendas}\n", relatorio)
        self.assertIn(f"Unidades vendidas: {unidades}\n", relatorio)
        self.assertIn(f"Faturamento: R$ {faturamento}\n", relatorio)

    def test_cadastro_entrada_listagem_consulta_e_venda_com_varios_itens(self):
        saida = self.executar([
            1, 101, "Arroz", "5,50", 2, 101, 10,
            1, 202, "Feijao", "8.00", 2, 202, 5,
            3, 4, 101, 5, 101, 2, 202, 1, 0, "20,00",
            4, 101, 4, 202, 6, 0,
        ])
        self.assertIn("Total da venda: R$ 19,00", saida)
        self.assertIn("Venda concluida. Troco: R$ 1,00", saida)
        self.assertEqual(self.estoque_final(saida, 101), 8)
        self.assertEqual(self.estoque_final(saida, 202), 4)
        self.conferir_relatorio(saida, 1, 3, "19,00")
        self.assertIn("101 | Arroz | Unidades: 2 | Receita: R$ 11,00", saida)
        self.assertIn("202 | Feijao | Unidades: 1 | Receita: R$ 8,00", saida)

    def test_estoque_insuficiente_nao_altera_saldo_nem_relatorio(self):
        saida = self.executar([
            1, 101, "Farinha", "3,00", 2, 101, 3,
            5, 101, 4, -1, 4, 101, 6, 0,
        ])
        self.assertIn("Estoque insuficiente", saida)
        self.assertEqual(self.estoque_final(saida, 101), 3)
        self.conferir_relatorio(saida, 0, 0, "0,00")

    def test_codigo_inexistente_em_entrada_consulta_e_venda(self):
        saida = self.executar([
            1, 101, "Farinha", "3,00", 2, 101, 3,
            2, 999, 4, 999, 5, 999, -1, 4, 101, 6, 0,
        ])
        self.assertEqual(saida.count("Codigo inexistente"), 3)
        self.assertEqual(self.estoque_final(saida, 101), 3)
        self.conferir_relatorio(saida, 0, 0, "0,00")

    def test_pagamento_insuficiente_e_cancelamento_preservam_estoque(self):
        saida = self.executar([
            1, 1, "Leite", "10,00", 2, 1, 4,
            5, 1, 2, 0, "15,00", 0, 4, 1, 6, 0,
        ])
        self.assertIn("Pagamento insuficiente. Faltam R$ 5,00", saida)
        self.assertEqual(self.estoque_final(saida, 1), 4)
        self.conferir_relatorio(saida, 0, 0, "0,00")

    def test_novo_valor_pago_nao_e_somado_ao_valor_insuficiente(self):
        saida = self.executar([
            1, 1, "Leite", "10", 2, 1, 2,
            5, 1, 1, 0, "5", "12,50", 4, 1, 6, 0,
        ])
        self.assertIn("Venda concluida. Troco: R$ 2,50", saida)
        self.assertEqual(self.estoque_final(saida, 1), 1)
        self.conferir_relatorio(saida, 1, 1, "10,00")

    def test_produto_repetido_no_carrinho_respeita_estoque_reservado(self):
        saida = self.executar([
            1, 1, "Biscoito", "2,50", 2, 1, 5,
            5, 1, 3, 1, 3, 1, 2, 0, 20, 4, 1, 6, 0,
        ])
        self.assertIn("Estoque insuficiente. Disponivel para este carrinho: 2", saida)
        self.assertIn("1 | Biscoito | 5 x R$ 2,50 = R$ 12,50", saida)
        self.assertIn("Venda concluida. Troco: R$ 7,50", saida)
        self.assertEqual(self.estoque_final(saida, 1), 0)
        self.conferir_relatorio(saida, 1, 5, "12,50")

    def test_entradas_invalidas_e_centavos_exatos(self):
        saida = self.executar([
            "abc", 9, 1, 0, 42, "   ", "Banana prata",
            "-1", "0", "1,999", "2,3x", "0,10",
            2, 42, -1, 0, "1.5", 3,
            5, 42, 3, 0, "abc", "0,29", "0,30", 4, 42, 6, 0,
        ])
        self.assertIn("Pagamento insuficiente. Faltam R$ 0,01", saida)
        self.assertIn("Venda concluida. Troco: R$ 0,00", saida)
        self.assertEqual(self.estoque_final(saida, 42), 0)
        self.conferir_relatorio(saida, 1, 3, "0,30")

    def test_codigo_duplicado_nao_substitui_produto(self):
        saida = self.executar([1, 101, "Original", "2,50", 1, 101, 4, 101, 6, 0])
        self.assertIn("Codigo ja cadastrado", saida)
        self.assertIn("Codigo: 101 | Nome: Original | Preco: R$ 2,50 | Estoque: 0", saida)
        self.conferir_relatorio(saida, 0, 0, "0,00")

    def test_relatorio_acumula_vendas_mas_nao_cancelamentos(self):
        saida = self.executar([
            1, 1, "Pao", "2,50", 2, 1, 10,
            5, 1, 2, 0, 5, 5, 1, 1, 0, 10,
            5, 1, 2, 0, 0, 4, 1, 6, 0,
        ])
        self.assertEqual(self.estoque_final(saida, 1), 7)
        self.conferir_relatorio(saida, 2, 3, "7,50")
        self.assertIn("1 | Pao | Unidades: 3 | Receita: R$ 7,50", saida)

    def test_limites_de_estoque_e_dinheiro_sem_transbordamento(self):
        saida = self.executar([
            1, 1, "Produto", "92233720368547758,08", "92233720368547758,07",
            2, 1, 2147483647, 2, 1, 1,
            5, 1, 2, -1, 4, 1, 6, 0,
        ])
        self.assertIn("Entrada recusada", saida)
        self.assertIn("Item recusado", saida)
        self.assertEqual(self.estoque_final(saida, 1), 2147483647)
        self.conferir_relatorio(saida, 0, 0, "0,00")

    def test_catalogo_cheio_recusa_novo_registro(self):
        entradas = []
        for codigo in range(1, 101):
            entradas.extend([1, codigo, f"Produto {codigo}", "1,00"])
        saida = self.executar(entradas + [1, 3, 0])
        self.assertIn("Cadastro cheio", saida)
        self.assertEqual(self.estoque_final(saida, 100), 0)
        self.assertNotIn("Codigo: 101 |", saida)

    def test_linha_longa_nao_contamina_campos_seguintes(self):
        saida = self.executar([1, 1, "X" * 500, "Nome correto", "1,00", 4, 1, 0])
        self.assertIn("Entrada muito longa", saida)
        self.assertIn("Codigo: 1 | Nome: Nome correto | Preco: R$ 1,00 | Estoque: 0", saida)

    def test_nova_execucao_comeca_sem_dados(self):
        self.executar([1, 1, "Temporario", "1,00", 2, 1, 7, 0])
        saida = self.executar([3, 6, 0])
        self.assertIn("Nenhum produto cadastrado", saida)
        self.conferir_relatorio(saida, 0, 0, "0,00")


if __name__ == "__main__":
    if not PROGRAMA.exists():
        raise SystemExit("Compile primeiro: compilar.bat no Windows, ou gcc -std=c11 pdv.c -o pdv.")
    unittest.main()
