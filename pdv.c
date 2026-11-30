#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PRODUTOS 100
#define TAM_NOME 81
#define TAM_ENTRADA 256

typedef struct {
    int codigo;
    char nome[TAM_NOME];
    long long preco_centavos;
    int estoque;
    long long unidades_vendidas;
} Produto;

typedef struct {
    Produto *produto;
    int quantidade;
} ItemVenda;

typedef struct {
    Produto produtos[MAX_PRODUTOS];
    int quantidade_produtos;
    long long vendas_concluidas;
    long long unidades_vendidas;
    long long faturamento_centavos;
} PDV;

static int ler_linha(const char *mensagem, char *texto, size_t capacidade) {
    for (;;) {
        size_t tamanho;
        int caractere;

        printf("%s", mensagem);
        fflush(stdout);
        if (fgets(texto, (int)capacidade, stdin) == NULL) {
            return 0;
        }
        tamanho = strlen(texto);
        if (tamanho > 0 && texto[tamanho - 1] == '\n') {
            texto[--tamanho] = '\0';
        } else {
            caractere = getchar();
            if (caractere == '\r') {
                caractere = getchar();
            }
            if (caractere != '\n' && caractere != EOF) {
                while (caractere != '\n' && caractere != EOF) {
                    caractere = getchar();
                }
                puts("Entrada muito longa. Digite novamente.");
                continue;
            }
        }
        if (tamanho > 0 && texto[tamanho - 1] == '\r') {
            texto[tamanho - 1] = '\0';
        }
        return 1;
    }
}

static int ler_inteiro(const char *mensagem, int minimo, int maximo, int *valor) {
    char texto[TAM_ENTRADA];

    while (ler_linha(mensagem, texto, sizeof texto)) {
        char *fim;
        long numero;

        errno = 0;
        numero = strtol(texto, &fim, 10);
        if (fim != texto) {
            while (isspace((unsigned char)*fim)) {
                ++fim;
            }
            if (errno != ERANGE && *fim == '\0' && numero >= minimo && numero <= maximo) {
                *valor = (int)numero;
                return 1;
            }
        }
        printf("Entrada invalida. Informe um inteiro entre %d e %d.\n", minimo, maximo);
    }
    return 0;
}

static int converter_dinheiro(const char *texto, long long *valor) {
    const unsigned char *p = (const unsigned char *)texto;
    long long reais = 0;
    const long long limite_reais = LLONG_MAX / 100;
    int centavos = 0;

    while (isspace(*p)) {
        ++p;
    }
    if (!isdigit(*p)) {
        return 0;
    }
    while (isdigit(*p)) {
        int digito = *p - '0';
        if (reais > (limite_reais - digito) / 10) {
            return 0;
        }
        reais = reais * 10 + digito;
        ++p;
    }
    if (*p == ',' || *p == '.') {
        ++p;
        if (!isdigit(*p)) {
            return 0;
        }
        centavos = (*p - '0') * 10;
        ++p;
        if (isdigit(*p)) {
            centavos += *p - '0';
            ++p;
        }
    }
    while (isspace(*p)) {
        ++p;
    }
    if (*p != '\0' || reais > (LLONG_MAX - centavos) / 100) {
        return 0;
    }
    *valor = reais * 100 + centavos;
    return 1;
}

static int ler_dinheiro(const char *mensagem, int permite_zero, long long *valor) {
    char texto[TAM_ENTRADA];

    while (ler_linha(mensagem, texto, sizeof texto)) {
        if (converter_dinheiro(texto, valor) && (permite_zero || *valor > 0)) {
            return 1;
        }
        puts("Valor invalido. Use um valor positivo com ate duas casas decimais, sem milhar.");
    }
    return 0;
}

static void imprimir_dinheiro(long long valor) {
    printf("R$ %lld,%02lld", valor / 100, valor % 100);
}

static Produto *buscar_produto(PDV *pdv, int codigo) {
    int i;
    for (i = 0; i < pdv->quantidade_produtos; ++i) {
        if (pdv->produtos[i].codigo == codigo) {
            return &pdv->produtos[i];
        }
    }
    return NULL;
}

static void mostrar_produto(const Produto *produto) {
    printf("Codigo: %d | Nome: %s | Preco: ", produto->codigo, produto->nome);
    imprimir_dinheiro(produto->preco_centavos);
    printf(" | Estoque: %d\n", produto->estoque);
}

static int cadastrar_produto(PDV *pdv) {
    int codigo;
    Produto *novo;

    if (pdv->quantidade_produtos == MAX_PRODUTOS) {
        puts("Cadastro cheio: limite de 100 produtos.");
        return 1;
    }
    if (!ler_inteiro("Codigo do novo produto: ", 1, INT_MAX, &codigo)) {
        return 0;
    }
    if (buscar_produto(pdv, codigo) != NULL) {
        puts("Codigo ja cadastrado. Nenhum produto foi alterado.");
        return 1;
    }
    novo = &pdv->produtos[pdv->quantidade_produtos];
    novo->codigo = codigo;
    for (;;) {
        size_t i = 0;
        if (!ler_linha("Nome do produto: ", novo->nome, sizeof novo->nome)) {
            return 0;
        }
        while (isspace((unsigned char)novo->nome[i])) {
            ++i;
        }
        if (novo->nome[i] != '\0') {
            break;
        }
        puts("O nome nao pode ficar vazio.");
    }
    if (!ler_dinheiro("Preco unitario: ", 0, &novo->preco_centavos)) {
        return 0;
    }
    novo->estoque = 0;
    novo->unidades_vendidas = 0;
    ++pdv->quantidade_produtos;
    puts("Produto cadastrado com estoque zero. Use a entrada em estoque para abastecer.");
    return 1;
}

static int entrada_estoque(PDV *pdv) {
    int codigo;
    int quantidade;
    Produto *produto;

    if (!ler_inteiro("Codigo do produto: ", 1, INT_MAX, &codigo)) {
        return 0;
    }
    produto = buscar_produto(pdv, codigo);
    if (produto == NULL) {
        puts("Codigo inexistente.");
        return 1;
    }
    if (!ler_inteiro("Quantidade recebida: ", 1, INT_MAX, &quantidade)) {
        return 0;
    }
    if (quantidade > INT_MAX - produto->estoque) {
        puts("Entrada recusada: o estoque excederia o limite de unidades.");
        return 1;
    }
    produto->estoque += quantidade;
    mostrar_produto(produto);
    return 1;
}

static void listar_produtos(const PDV *pdv) {
    int i;
    if (pdv->quantidade_produtos == 0) {
        puts("Nenhum produto cadastrado.");
        return;
    }
    puts("\n--- PRODUTOS ---");
    for (i = 0; i < pdv->quantidade_produtos; ++i) {
        mostrar_produto(&pdv->produtos[i]);
    }
}

static int consultar_produto(PDV *pdv) {
    int codigo;
    Produto *produto;
    if (!ler_inteiro("Codigo para consulta: ", 1, INT_MAX, &codigo)) {
        return 0;
    }
    produto = buscar_produto(pdv, codigo);
    if (produto == NULL) {
        puts("Codigo inexistente.");
    } else {
        mostrar_produto(produto);
    }
    return 1;
}

static int realizar_venda(PDV *pdv) {
    ItemVenda carrinho[MAX_PRODUTOS];
    int quantidade_itens = 0;
    long long total = 0;
    long long unidades = 0;
    long long pago;
    int i;

    puts("\n--- VENDA: 0 finaliza o carrinho; -1 cancela ---");
    for (;;) {
        int codigo;
        int quantidade;
        int posicao;
        int reservado;
        int disponivel;
        Produto *produto;

        if (!ler_inteiro("Codigo do item: ", -1, INT_MAX, &codigo)) {
            puts("Entrada encerrada. Venda cancelada; estoque inalterado.");
            return 0;
        }
        if (codigo == -1) {
            puts("Venda cancelada; estoque inalterado.");
            return 1;
        }
        if (codigo == 0) {
            break;
        }
        produto = buscar_produto(pdv, codigo);
        if (produto == NULL) {
            puts("Codigo inexistente. O item nao foi incluido.");
            continue;
        }
        for (posicao = 0; posicao < quantidade_itens; ++posicao) {
            if (carrinho[posicao].produto == produto) {
                break;
            }
        }
        reservado = posicao < quantidade_itens ? carrinho[posicao].quantidade : 0;
        disponivel = produto->estoque - reservado;
        if (disponivel == 0) {
            puts("Estoque insuficiente. Disponivel para este carrinho: 0.");
            continue;
        }
        if (!ler_inteiro("Quantidade do item: ", 1, INT_MAX, &quantidade)) {
            puts("Entrada encerrada. Venda cancelada; estoque inalterado.");
            return 0;
        }
        if (quantidade > disponivel) {
            printf("Estoque insuficiente. Disponivel para este carrinho: %d.\n", disponivel);
            continue;
        }
        if (quantidade > (LLONG_MAX - total) / produto->preco_centavos) {
            puts("Item recusado: o total da venda excederia o limite monetario.");
            continue;
        }
        if (posicao == quantidade_itens) {
            carrinho[posicao].produto = produto;
            carrinho[posicao].quantidade = 0;
            ++quantidade_itens;
        }
        carrinho[posicao].quantidade += quantidade;
        total += produto->preco_centavos * quantidade;
        unidades += quantidade;
        printf("Item incluido. Total parcial: ");
        imprimir_dinheiro(total);
        putchar('\n');
    }
    if (quantidade_itens == 0) {
        puts("Carrinho vazio. Venda cancelada.");
        return 1;
    }
    puts("\n--- RESUMO DA VENDA ---");
    for (i = 0; i < quantidade_itens; ++i) {
        const ItemVenda *item = &carrinho[i];
        printf("%d | %s | %d x ", item->produto->codigo, item->produto->nome, item->quantidade);
        imprimir_dinheiro(item->produto->preco_centavos);
        printf(" = ");
        imprimir_dinheiro(item->produto->preco_centavos * item->quantidade);
        putchar('\n');
    }
    printf("Total da venda: ");
    imprimir_dinheiro(total);
    putchar('\n');
    if (total > LLONG_MAX - pdv->faturamento_centavos || unidades > LLONG_MAX - pdv->unidades_vendidas) {
        puts("Limite do relatorio atingido. Venda cancelada; estoque inalterado.");
        return 1;
    }
    for (;;) {
        if (!ler_dinheiro("Valor total recebido (0 cancela): ", 1, &pago)) {
            puts("Entrada encerrada. Venda cancelada; estoque inalterado.");
            return 0;
        }
        if (pago == 0) {
            puts("Venda cancelada; estoque inalterado.");
            return 1;
        }
        if (pago >= total) {
            break;
        }
        printf("Pagamento insuficiente. Faltam ");
        imprimir_dinheiro(total - pago);
        puts(". Informe o valor total novamente, ou 0 para cancelar.");
    }
    for (i = 0; i < quantidade_itens; ++i) {
        Produto *produto = carrinho[i].produto;
        produto->estoque -= carrinho[i].quantidade;
        produto->unidades_vendidas += carrinho[i].quantidade;
    }
    ++pdv->vendas_concluidas;
    pdv->unidades_vendidas += unidades;
    pdv->faturamento_centavos += total;
    printf("Venda concluida. Troco: ");
    imprimir_dinheiro(pago - total);
    putchar('\n');
    return 1;
}

static void relatorio_dia(const PDV *pdv) {
    int i;
    puts("\n--- RELATORIO DO DIA (sessao atual) ---");
    printf("Vendas concluidas: %lld\n", pdv->vendas_concluidas);
    printf("Unidades vendidas: %lld\n", pdv->unidades_vendidas);
    printf("Faturamento: ");
    imprimir_dinheiro(pdv->faturamento_centavos);
    putchar('\n');
    if (pdv->vendas_concluidas == 0) {
        puts("Nenhuma venda concluida nesta sessao.");
    }
    for (i = 0; i < pdv->quantidade_produtos; ++i) {
        const Produto *produto = &pdv->produtos[i];
        if (produto->unidades_vendidas > 0) {
            printf("%d | %s | Unidades: %lld | Receita: ", produto->codigo, produto->nome, produto->unidades_vendidas);
            imprimir_dinheiro(produto->preco_centavos * produto->unidades_vendidas);
            putchar('\n');
        }
    }
}

static void mostrar_menu(void) {
    puts("\n=== PDV DO MERCADINHO ===");
    puts("1 - Cadastrar produto");
    puts("2 - Entrada em estoque");
    puts("3 - Listar produtos");
    puts("4 - Consultar produto");
    puts("5 - Realizar venda");
    puts("6 - Relatorio do dia");
    puts("0 - Sair (descarta todos os dados)");
}

int main(void) {
    PDV pdv;
    int executando = 1;

    pdv.quantidade_produtos = 0;
    pdv.vendas_concluidas = 0;
    pdv.unidades_vendidas = 0;
    pdv.faturamento_centavos = 0;
    while (executando) {
        int opcao;
        mostrar_menu();
        if (!ler_inteiro("Opcao: ", 0, 6, &opcao)) {
            break;
        }
        switch (opcao) {
            case 0: executando = 0; break;
            case 1: executando = cadastrar_produto(&pdv); break;
            case 2: executando = entrada_estoque(&pdv); break;
            case 3: listar_produtos(&pdv); break;
            case 4: executando = consultar_produto(&pdv); break;
            case 5: executando = realizar_venda(&pdv); break;
            case 6: relatorio_dia(&pdv); break;
            default: break;
        }
    }
    puts("Programa encerrado. Todos os dados da sessao foram descartados.");
    return EXIT_SUCCESS;
}
