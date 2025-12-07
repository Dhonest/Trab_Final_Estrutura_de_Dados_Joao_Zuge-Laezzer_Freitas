#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>

typedef struct {
    int id;
    char nome[100];
    int idade;
    float nota;
} Aluno;

Aluno *alunos = NULL;
int total = 0;

int ler_inteiro(const char *prompt, int *out) {
    char buf[128];
    char *end;
    long val;

    while (1) {
        printf("%s", prompt);

        if (!fgets(buf, sizeof(buf), stdin)) {
            return 0;
        }

        errno = 0;
        val = strtol(buf, &end, 10);

        if (end == buf || (*end != '\n' && *end != '\0')) {
            printf("Entrada invalida. Digite um numero inteiro.\n");
            continue;
        }

        if ((val == LONG_MIN || val == LONG_MAX) && errno == ERANGE) {
            printf("Valor fora do intervalo.\n");
            continue;
        }

        *out = (int)val;
        return 1;
    }
}

int ler_float(const char *prompt, float *out) {
    char buf[128];
    char *end;
    float val;

    while (1) {
        printf("%s", prompt);

        if (!fgets(buf, sizeof(buf), stdin)) {
            return 0;
        }

        errno = 0;
        val = strtof(buf, &end);

        if (end == buf || (*end != '\n' && *end != '\0')) {
            printf("Entrada invalida. Digite um numero real (ex: 7.5).\n");
            continue;
        }

        *out = val;
        return 1;
    }
}

void ler_string(const char *prompt, char *out, size_t maxlen) {
    char buf[256];

    printf("%s", prompt);

    if (!fgets(buf, sizeof(buf), stdin)) {
        out[0] = '\0';
        return;
    }

    buf[strcspn(buf, "\n")] = '\0';
    strncpy(out, buf, maxlen - 1);
    out[maxlen - 1] = '\0';
}

int procurar(int id) {
    int i = 0;
    while (i < total) {
        if (alunos[i].id == id) {
            return i;
        }
        i++;
    }
    return -1;
}

void listar() {
    if (total == 0) {
        printf("\nNenhum aluno cadastrado.\n");
        return;
    }

    printf("\n==== LISTA DE ALUNOS (%d) ====\n", total);

    for (int i = 0; i < total; i++) {
        printf("%d | %s | %d | %.2f\n",
               alunos[i].id,
               alunos[i].nome,
               alunos[i].idade,
               alunos[i].nota);
    }
}

int inserir() {
    Aluno novo;

    if (!ler_inteiro("\nID: ", &novo.id)) {
        return 0;
    }

    if (procurar(novo.id) != -1) {
        printf("Esse ID ja esta cadastrado.\n");
        return 0;
    }

    ler_string("Nome: ", novo.nome, sizeof(novo.nome));

    if (!ler_inteiro("Idade: ", &novo.idade)) {
        return 0;
    }

    if (!ler_float("Nota: ", &novo.nota)) {
        return 0;
    }

    Aluno *tmp = realloc(alunos, (total + 1) * sizeof(Aluno));

    if (!tmp) {
        printf("Erro de memoria.\n");
        return 0;
    }

    alunos = tmp;

    int i = total - 1;
    while (i >= 0 && alunos[i].id > novo.id) {
        alunos[i + 1] = alunos[i];
        i--;
    }

    alunos[i + 1] = novo;
    total++;

    printf("Aluno inserido com sucesso.\n");
    return 1;
}

int remover() {
    if (total == 0) {
        printf("\nNenhum aluno para remover.\n");
        return 0;
    }

    int id;
    if (!ler_inteiro("\nID para remover: ", &id)) {
        return 0;
    }

    int pos = procurar(id);

    if (pos == -1) {
        printf("Aluno nao encontrado.\n");
        return 0;
    }

    char resp[8];
    ler_string("Confirmar remocao (s/n): ", resp, sizeof(resp));

    if (!(resp[0] == 's' || resp[0] == 'S')) {
        printf("Operacao cancelada.\n");
        return 0;
    }

    for (int i = pos; i < total - 1; i++) {
        alunos[i] = alunos[i + 1];
    }

    total--;

    if (total == 0) {
        free(alunos);
        alunos = NULL;
    } else {
        Aluno *tmp = realloc(alunos, total * sizeof(Aluno));
        if (tmp) {
            alunos = tmp;
        }
    }

    printf("Aluno removido.\n");
    return 1;
}

int alterar() {
    if (total == 0) {
        printf("\nNenhum aluno para alterar.\n");
        return 0;
    }

    int id;
    if (!ler_inteiro("\nID para alterar: ", &id)) {
        return 0;
    }

    int pos = procurar(id);

    if (pos == -1) {
        printf("Aluno nao encontrado.\n");
        return 0;
    }

    ler_string("Novo nome: ", alunos[pos].nome, sizeof(alunos[pos].nome));

    if (!ler_inteiro("Nova idade: ", &alunos[pos].idade)) {
        return 0;
    }

    if (!ler_float("Nova nota: ", &alunos[pos].nota)) {
        return 0;
    }

    printf("Dados atualizados.\n");
    return 1;
}

int salvar() {
    FILE *f = fopen("dados.csv", "w");

    if (!f) {
        printf("Erro ao abrir o arquivo para salvar.\n");
        return 0;
    }

    for (int i = 0; i < total; i++) {
        fprintf(f, "%d;%s;%d;%.2f\n",
                alunos[i].id,
                alunos[i].nome,
                alunos[i].idade,
                alunos[i].nota);
    }

    fclose(f);
    printf("Dados salvos em dados.csv\n");
    return 1;
}

int carregar() {
    FILE *f = fopen("dados.csv", "r");
    if (!f) {
        return 0;
    }

    char linha[256];

    while (fgets(linha, sizeof(linha), f)) {
        Aluno a;
        if (sscanf(linha, "%d;%99[^;];%d;%f", &a.id, a.nome, &a.idade, &a.nota) == 4) {
            Aluno *tmp = realloc(alunos, (total + 1) * sizeof(Aluno));

            if (!tmp) {
                fclose(f);
                return 0;
            }

            alunos = tmp;

            int i = total - 1;
            while (i >= 0 && alunos[i].id > a.id) {
                alunos[i + 1] = alunos[i];
                i--;
            }

            alunos[i + 1] = a;
            total++;
        }
    }

    fclose(f);
    return 1;
}

int main() {
    carregar();

    while (1) {
        int opcao;

        printf("\n===== MENU =====\n");
        printf("1 - Inserir\n");
        printf("2 - Listar\n");
        printf("3 - Remover\n");
        printf("4 - Alterar\n");
        printf("5 - Salvar\n");
        printf("0 - Sair\n");

        if (!ler_inteiro("Escolha: ", &opcao)) {
            break;
        }

        if (opcao == 0) {
            salvar();
            break;
        }

        if (opcao == 1) inserir();
        else if (opcao == 2) listar();
        else if (opcao == 3) remover();
        else if (opcao == 4) alterar();
        else if (opcao == 5) salvar();
        else printf("Opcao invalida.\n");
    }

    free(alunos);
    printf("Programa encerrado.\n");
    return 0;
}