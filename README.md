# Sistemas Hardware-Software — BCC Insper (4º semestre)

Implementações em **C11/POSIX** e traduções de engenharia reversa **x86-64 → C** baseadas no material oficial de [Sistemas Hardware-Software (Insper)](https://insper.github.io/SistemasHardwareSoftwareBCC/), cobrindo a disciplina inteira: da representação de dados na CPU e na RAM até processos, sinais, threads e sincronização.

> **Status:** ✅ **Disciplina concluída (Parte 1/2 + Parte 2/2)** — Aulas 01 a 10 (Inteiros, RAM, x86-64 e engenharia reversa), Aulas 11 a 20 (processos, `exec`, E/S POSIX, sinais, threads, mutex e semáforos), questões de revisão, simulado da AF, Lab02 Processos e Lab03 Threads.

## Resumo

O projeto reconstrói, em C legível e testado, o que a CPU faz por baixo dos programas: como inteiros são representados em bits e complemento de 2, como os dados ficam na RAM (endianness, alinhamento e padding de `struct`) e como ler código de máquina **x86-64** e voltar para C. Os exercícios de engenharia reversa da disciplina vêm como binários ELF x86-64 sem código-fonte (`.o` e executáveis); aqui cada um foi desmontado com `objdump -d`, traduzido para uma função C equivalente e conferido por testes.

Na Parte 2, cada tema vira um módulo com funções testáveis e um programa de demonstração, e os resultados dos processos filhos voltam ao pai por pipes ou pelo código de saída. Cada módulo tem um programa de linha de comando (`*_cli`) que mostra os resultados. Por que importa: entender registradores, flags, pilha e convenção de chamada é a base para depurar com `gdb`, entender desempenho, bugs de memória e segurança de baixo nível.

## Demonstração — saída real dos 7 programas

Saídas capturadas rodando os binários compilados com `make` neste repositório.

### `inteiros_cli` — bases, truncamento, extensão de sinal e overflow

```console
$ ./build/inteiros_cli
unsigned short (-1) = 65535 | bin=1111111111111111 | hex=0xffff
80000 truncado para 16 bits = 14464 (80000 mod 65536)
extensao_sinal(0xF6, 8 bits) = -10
INT32_MAX + 1 segura? overflow
popcount(0xDEADBEEF) = 24
```

Leitura: `(unsigned short)-1` vira 65535 (todos os 16 bits em 1); cortar 80000 para 16 bits fica com o resto da divisão por 65536; `0xF6` como `signed char` é −10; e a soma segura detecta que `INT32_MAX + 1` estouraria.

### `ram_cli` — endianness, dump de memória e padding de `struct player`

```console
$ ./build/ram_cli
Arquitetura: little-endian
0x12345678 na RAM: 78 56 34 12
player_original: sizeof=48 (uteis=37, padding=11) offsets=[icon=0, level=8, name=16, score=40]
player_compacto: sizeof=40 (uteis=37, padding=3) offsets=[level=0, score=8, name=16, icon=36]
```

O dump mostra o little-endian: o byte menos significativo (`78`) fica no menor endereço. E os mesmos 37 bytes úteis ocupam **48 bytes** ou **40 bytes** dependendo só da ordem dos campos:

```text
struct player_original                         struct player_compacto
  char icon_id;   long level;                    long level;   long score;
  char name[20];  long score;                    char name[20]; char icon_id;

offset  0        8                 36   40        48     offset  0        8        16                  36 37     40
        |icon| padding |  level   |  name[20]  |pad|  score  |          |  level   |  score   |  name[20]  |ic|pad|
        | 1B |   7B    |    8B    |    20B     |4B |    8B   |          |    8B    |    8B    |    20B     |1B|3B|
        sizeof = 48 B, padding = 11 B                   sizeof = 40 B, padding = 3 B
```

### `funcoes_cli` — tradução de `04-funcoes-mov` (mov, lea, ponteiros, divisão)

```console
$ ./build/funcoes_cli
fn_ex1(10, 3) = 7
fn_ex2(5, &b) -> b = 15
fn_ex3(&dst, &7) -> dst = 49
fn_ex4(5, 2) + fn_ex4(2, 2) = 78
fn_ex5(10, 3) -> q=3, r=1
```

### `condicionais_cli` — flags e `setcc` com e sem sinal

```console
$ ./build/condicionais_cli
cond_ex1(11)=1 cond_ex2(5,10)=1 cond_ex3(5,2)=1
cond_fun4(1,7)=14 cond_ex5(3,-1)=8 cond_ex6(5,2)=-5
comb_ex1(2,3,4)=1 comb_ex2(3,5)=16 comb_ex3(3,5)=(1,0,0)
comb_ex4(20,'A')=3 comb_ex4(15,'Z')=3 comb_ex4(20,'C')=-1
```

### `loops_cli` — laços traduzidos do assembly

```console
$ ./build/loops_cli
soma_2n(10) = 4
funcao_slide(10, 20) = 110
soma_faixa(1, 100) = 5050
fatorial_iter(12) = 479001600
mdc_euclides(48, 18) = 6
```

### `locais_cli` — variáveis locais na pilha

```console
$ ./build/locais_cli
locais_func1 -> a=11, b=13
classifica_sinal(-5)=Negativo | classifica_sinal(0)=Positivo!
ordena3(30,10,20) -> (10, 20, 30)
```

`classifica_sinal(0)` responde "Positivo!" porque o binário usa `js`, que só desvia quando o valor é negativo.

### `arrays_cli` — endereçamento indexado e revisão da AI

```console
$ ./build/arrays_cli
arr_soma = 32
arr_soma_menor_terceiro({4,7,15}) = 1
arr_first_neg = 3
rev_preenche_u16 = [0, 10, 20]
rev_soma_multiplos4(5) = 40
```

## Demonstração — x86-64 → C lado a lado

Assembly obtido com `objdump -d` nos binários de referência da disciplina; à direita, a tradução em C deste repositório.

**`04-funcoes-mov/ex1.o` → `fn_ex1`** (argumentos em `%edi` e `%esi`, retorno em `%eax`)

<table>
<tr><th>x86-64</th><th>C</th></tr>
<tr><td>

<pre lang="asm"><code>movl %edi, %eax
subl %esi, %eax
retq</code></pre>

</td><td>

<pre lang="c"><code>int fn_ex1(int a, int b) {
    return a - b;
}</code></pre>

</td></tr>
</table>

**`04-funcoes-mov/ex5` → `fn_ex5`** (divisão com sinal: `cltd` estende `%eax` para `%edx:%eax`, `idivl` deixa quociente em `%eax` e resto em `%edx`)

<table>
<tr><th>x86-64</th><th>C</th></tr>
<tr><td>

<pre lang="asm"><code>movl  %edi, %eax
movq  %rdx, %rdi
cltd
idivl %esi
movl  %eax, (%rdi)   # quociente
movl  %edx, (%rcx)   # resto
retq</code></pre>

</td><td>

<pre lang="c"><code>void fn_ex5(int a, int b, int *quociente, int *resto) {
    *quociente = a / b;
    *resto = a % b;
}</code></pre>

</td></tr>
</table>

**`09-arrays/ex1.o` → `arr_soma`** (endereçamento indexado `(%rdi,%rcx,4)` = `v[i]`)

<table>
<tr><th>x86-64</th><th>C</th></tr>
<tr><td>

<pre lang="asm"><code>movl   $0x0, %edx        # i = 0
movl   $0x0, %eax        # total = 0
jmp    Lcond
Lbody:
movslq %edx, %rcx
addl   (%rdi,%rcx,4), %eax
addl   $0x1, %edx
Lcond:
cmpl   %esi, %edx
jl     Lbody
retq</code></pre>

</td><td>

<pre lang="c"><code>int arr_soma(const int *v, int n) {
    int total = 0;
    for (int i = 0; i &lt; n; i++) {
        total += v[i];
    }
    return total;
}</code></pre>

</td></tr>
</table>

**`07-loops/ex1` → `soma_2n`** (`shrl` e `ja` são operações **sem sinal**)

<table>
<tr><th>x86-64</th><th>C</th></tr>
<tr><td>

<pre lang="asm"><code>movl $0x1, %eax
jmp  Lcond
Lbody:
shrl %edi
addl $0x1, %eax
Lcond:
cmpl $0x1, %edi
ja   Lbody
retq</code></pre>

</td><td>

<pre lang="c"><code>int soma_2n(unsigned int n) {
    int count = 1;
    while (n &gt; 1U) {
        n &gt;&gt;= 1U;
        count++;
    }
    return count;
}</code></pre>

</td></tr>
</table>

**`08-variaveis-locais/ex2` → `locais_func1`** (reserva 16 bytes na pilha para `a` e `b` e passa o endereço delas para `func2`)

<table>
<tr><th>x86-64</th><th>C</th></tr>
<tr><td>

<pre lang="asm"><code>subq  $0x10, %rsp
movl  $0xa, 0xc(%rsp)    # a = 10
movl  $0xb, 0x8(%rsp)    # b = 11
leaq  0xc(%rsp), %rdi
callq func2              # a -&gt; 11
addl  $0x1, 0x8(%rsp)    # b -&gt; 12
leaq  0x8(%rsp), %rdi
callq func2              # b -&gt; 13
addq  $0x10, %rsp
retq</code></pre>

</td><td>

<pre lang="c"><code>void locais_func1(int *out_a, int *out_b) {
    int a = 10;
    int b = 11;
    locais_func2(&amp;a);
    b += 1;
    locais_func2(&amp;b);
    if (out_a) *out_a = a;
    if (out_b) *out_b = b;
}</code></pre>

</td></tr>
</table>

## Diagrama — stack frame de `func1` (System V AMD64)

```mermaid
flowchart TB
    subgraph antes["antes de subq $0x10, %rsp"]
        R0["(%rsp) = endereço de retorno<br/>colocado pelo call"]
    end
    subgraph frame["stack frame de func1: 16 bytes reservados"]
        direction TB
        S1["0xc(%rsp): a = 10  → func2(&a) → 11"]
        S2["0x8(%rsp): b = 11  → b += 1 → 12 → func2(&b) → 13"]
        S3["0x0(%rsp) .. 0x7(%rsp): espaço reservado"]
    end
    subgraph conv["convenção de chamada System V AMD64"]
        C1["argumentos inteiros: %rdi, %rsi, %rdx, %rcx, %r8, %r9"]
        C2["retorno: %rax"]
        C3["pilha cresce para endereços menores"]
    end
    antes -->|"subq $0x10, %rsp"| frame
    frame -->|"leaq 0xc(%rsp), %rdi / leaq 0x8(%rsp), %rdi"| conv
    frame -->|"addq $0x10, %rsp ; retq"| antes
```

## Parte 2/2 — Processos, E/S POSIX, sinais, threads e sincronização

A segunda metade sai do "como a CPU executa um programa" e vai para "como o sistema operacional gerencia programas": criar processos (`fork`), trocar o programa de um processo (`exec`), esperar filhos e ler como terminaram (`wait`/`waitpid`), falar com arquivos por descritores (`open`/`read`/`write`/`close`), redirecionar e ligar programas (`dup2`, `pipe`), reagir a sinais (`sigaction`) e dividir trabalho entre threads (`pthreads`) com mutex e semáforos. Fecha com os dois labs da segunda metade: um downloader paralelo de páginas (`web_downloader`, com `libcurl`) e um **Sort-Merge externo paralelo**.

### Demonstração — processos, `exec` e E/S POSIX

**`processos_cli` — `fork`, memória separada, `wait` e árvore de processos (Aula 11)**

```console
$ ./build/processos_cli
pid do processo principal: 5294
exemplo1-fork: variavel no pai = 5, no filho = 10 (memorias separadas)
8 filhos: 9 processos executaram o corpo
Eu sou o processo pai, pid=5294, meu id do programa é 0
Eu sou um processo filho, meu id do programa é 1
Eu sou um processo filho, meu id do programa é 2
Eu sou um processo filho, meu id do programa é 3
Eu sou um processo filho, meu id do programa é 4
Eu sou um processo filho, meu id do programa é 5
Eu sou um processo filho, meu id do programa é 6
Eu sou um processo filho, meu id do programa é 7
Eu sou um processo filho, meu id do programa é 8
Filho acabou
Terminou normal?: 1
Valor de retorno: 2
dobro_e_metade(21): dobro = 42, metade = 10.5
quatro_operacoes(20, 4): sub=16 soma=24 div=5 mul=80
arvore_processos: 5 processos; criador de P1..P5 = 0 1 1 3 3 (0 = nenhum)
filhos_do_mesmo_pai(4): 4 filhos, codigos de saida = 1 2 3 4
conta_menores_paralelo(c=5, 3 filhos): parciais = [2, 2, 2], total = 6
waitpid(WNOHANG) com filho vivo retornou 0
```

O filho sai do laço com `_exit`, então os 8 filhos geram exatamente 9 processos (e não netos). Os resultados dos filhos voltam ao pai por `pipe` ou pelo código de saída lido com `waitpid`.

```mermaid
flowchart TB
    P1["P1 · processo pai"] --> P2["P2 · filho de P1"]
    P1 --> P3["P3 · filho de P1"]
    P3 --> P4["P4 · filho de P3"]
    P3 --> P5["P5 · filho de P3"]
    P2 -. "pipe: (2, 1)" .-> R["P1 lê os registros<br/>e espera P2 e P3"]
    P4 -. "pipe: (4, 3)" .-> R
    P5 -. "pipe: (5, 3)" .-> R
    P3 -- "espera P4 e P5<br/>antes de terminar" --> R
```

**`exec_cli` — `fork` + `execvp` + `waitpid` (Aula 12 e SisCoin do simulado)**

```console
$ ./build/exec_cli
argc deste programa = 1, argv[0] = ./build/exec_cli
soma 10 2.5 abc 7 = 19.5 (abc conta como 0)
classifica_pares via fork+exec de eh_par: 10->par 7->impar 0->par 42->par | parou em -3 (eh_par retornou -1)
SisCoin abc123 -> def456: resultado 0 apos 3 tentativas
SisCoin com valor -4: resultado -1 apos 1 tentativa(s)
$ ./build/soma 10 2.5 abc 7
soma = 19.5
$ ./build/eh_par 10; echo $?
1
$ ./build/eh_par -2; echo $?
255
```

`eh_par -2` retorna −1, mas o shell mostra 255: o código de saída tem só 8 bits. Por isso o pai converte com `(char)WEXITSTATUS(status)` para recuperar o −1.

```mermaid
sequenceDiagram
    participant Pai
    participant Filho
    participant Prog as ./build/eh_par
    Pai->>Filho: fork()
    Filho->>Prog: execvp("./build/eh_par", ["eh_par", "10", NULL])
    Note over Filho,Prog: a imagem do filho é substituída;<br/>se o exec der certo, nada depois dele executa
    Prog-->>Pai: exit(1)  (par)
    Pai->>Pai: waitpid(filho, &status) → (char)WEXITSTATUS(status) = 1
```

**`io_cli` — `open`/`read`/`write`, `proxima_linha`, pipes e `dup2` (Aula 13 e revisão)**

```console
$ ./build/io_cli
copia_arquivo(origem -> destino, buffer 100): 50 bytes
permissoes de destino.txt: 0640
copia sem sobrescrever em destino existente: COPIA_DESTINO_EXISTE
proxima_linha + filtro de maiusculas:
  2 linhas comecam com maiuscula:
Abacaxi
Zebra
pipe ida e volta: "processos e pipes" -> "sepip e sossecorp"
dup2: conteudo de redir.txt = escrito pelo filho com stdout redirecionado via dup2
pipeline printf | sort (saida em arquivo):
abacaxi
banana
banana
pera
```

```mermaid
flowchart LR
    A["filho A<br/>printf"] -- "dup2(p[1], stdout)" --> P(["pipe p"])
    P -- "dup2(p[0], stdin)" --> B["filho B<br/>sort"]
    B -- "dup2(arquivo, stdout)" --> F["pipeline.txt"]
    Pai["pai"] -- "fecha p[0] e p[1]<br/>(senão B nunca vê EOF)" --> P
    Pai -- "waitpid A e B" --> B
```

### Demonstração — sinais (Aulas 14 e 15)

```console
$ ./build/sinais_cli
filho que fez exit(2): WIFEXITED=1 WEXITSTATUS=2 WIFSIGNALED=0
filho morto com kill(SIGKILL): WIFEXITED=0 WIFSIGNALED=1 WTERMSIG=9 (Killed: 9)
filho morto com kill(SIGINT):  WIFEXITED=0 WIFSIGNALED=1 WTERMSIG=2 (Interrupt: 2)
SIGUSR2 enviado dentro do handler de SIGUSR1, sem bloqueio: ordem = 12ba
mesmo experimento com SIGUSR2 na sa_mask do handler:       ordem = 1a2b
$ ./build/tres_ctrl_c auto
Meu pid: 5353
Chamou Ctrl+C
Chamou Ctrl+C
Chamou Ctrl+C
$ echo $?
130
$ ./build/pi_sigint /tmp/pi_demo.txt auto
PID: 5354
SIGINT recebido: pi ~= 3.1414724298 (48243725 pontos)
valor salvo em /tmp/pi_demo.txt
$ cat /tmp/pi_demo.txt
3.1414724298
```

Sem bloqueio, o `SIGUSR2` entra no meio do handler de `SIGUSR1` (`12ba`: entra USR1, entra USR2, sai USR2, sai USR1). Colocando `SIGUSR2` na `sa_mask`, ele só é entregue depois (`1a2b`). O `tres_ctrl_c` termina com 130 (= 128 + 2) porque, no terceiro `SIGINT`, restaura `SIG_DFL` e reenvia o sinal para si mesmo. No `pi_sigint` (simulado da AF), o handler só liga uma flag `volatile sig_atomic_t`; imprimir e gravar `pi.txt` com `open`/`write`/`close` acontece no laço principal.

```mermaid
stateDiagram-v2
    [*] --> Rodando
    Rodando --> Handler1: SIGINT nº 1 → "Chamou Ctrl+C"
    Handler1 --> Rodando
    Rodando --> Handler2: SIGINT nº 2 → "Chamou Ctrl+C"
    Handler2 --> Rodando
    Rodando --> Handler3: SIGINT nº 3 → "Chamou Ctrl+C"
    Handler3 --> Padrao: sigaction(SIGINT, SIG_DFL)<br/>kill(getpid(), SIGINT)
    Padrao --> [*]: termina por SIGINT (shell vê 130)
```

### Demonstração — threads, mutex e semáforos (Aulas 16 a 20)

**`threads_cli` e `sync_cli`**

```console
$ ./build/threads_cli
4 threads multiplicando (a, b): (2,10)=20 (3,10)=30 (4,10)=40 (5,10)=50
indices vistos pelas 8 threads (cada um no heap): 0 1 2 3 4 5 6 7
soma_indices_threads(100) = 4950
$ ./build/sync_cli
vetor com 2000000 doubles, soma sequencial = 4999997.5, 4 threads
sem protecao (corrida)   soma =    1283795.0  (ERRADO)   tempo = 0.0021 s
mutex por elemento       soma =    4999997.5  (correto)  tempo = 0.0492 s
mutex por thread         soma =    4999997.5  (correto)  tempo = 0.0004 s
parciais sem mutex       soma =    4999997.5  (correto)  tempo = 0.0004 s
```

A soma sem proteção perde atualizações (duas threads leem o mesmo valor e uma sobrescreve a outra). O mutex a cada elemento corrige, mas serializa tudo e fica bem mais lento; acumular numa variável local e travar o mutex uma vez por thread, ou devolver somas parciais, dá o mesmo resultado correto quase sem custo. Os tempos variam entre execuções.

**`semaforos_cli`**

```console
$ ./build/semaforos_cli
rendez-vous (A,B antes de C,D): ordem = ABDC
barreira com 4 threads: posicoes 'antes' = 0 1 2 3 | posicoes 'depois' = 5 6 7 4
10 threads, maximo 2 simultaneas: pico observado = 2
produtor-consumidor (3 produtores, 2 consumidores, buffer 5, 1000 itens): consumidos = 1000, soma = 500500 (esperado 500500), pico do buffer = 5
revisao Aula 20 parte 2: ordem = ABCEGHFD
simulado AF questao 1: ordem = ABCDE
simulado AF questao 4 (11 palavras, max 2 threads):
RESULTADO:
TOTAL CLASSE 0: 5
TOTAL CLASSE 1: 2
TOTAL CLASSE 2: 4
pico de threads classificando ao mesmo tempo = 2
```

A ordem muda a cada execução, mas as dependências não: no rendez-vous, `A` e `B` sempre aparecem antes de `C` e `D`; na barreira, todas as posições "antes" (0–3) vêm antes de todas as "depois" (4–7). Os testes repetem esses cenários 20 a 50 vezes.

```mermaid
flowchart LR
    subgraph prod["produtores (3)"]
        P1["produtor"]
    end
    subgraph buf["buffer circular (capacidade 5)"]
        B["[ ][ ][ ][ ][ ]<br/>índices inicio / fim"]
    end
    subgraph cons["consumidores (2)"]
        C1["consumidor"]
    end
    P1 -- "sem_wait(vazios)<br/>insere · sem_post(cheios)" --> B
    B -- "sem_wait(cheios)<br/>retira · sem_post(vazios)" --> C1
    M["mutex protege<br/>índices e ocupação"] -.-> B
```

```mermaid
flowchart TB
    subgraph t1["Thread 1"]
        A1["A"] --> E1["E"]
    end
    subgraph t2["Thread 2"]
        B2["B"]
    end
    subgraph t3["Thread 3"]
        C3["C"]
    end
    subgraph t4["Thread 4"]
        D4["D"]
    end
    A1 -- "sem_post(a_pronto) ×3" --> B2
    A1 --> C3
    A1 --> D4
    B2 -- "sem_post(b_pronto)" --> E1
    C3 -- "sem_post(c_pronto)" --> E1
    D4 -- "sem_post(d_pronto)" --> E1
```

O segundo diagrama é a questão 1 do simulado da AF: `A` antes de `B`, `C` e `D`, e `E` só depois das três, sem criar dependências extras entre `B`, `C` e `D`.

### Demonstração — labs

**Lab02 Processos — `web_downloader`** (servidor HTTP local em `127.0.0.1:18200`)

```console
$ ./build/web_downloader http://127.0.0.1:18200/pagina.html
http://127.0.0.1:18200/pagina.html baixada com sucesso!
$ cat lista.txt
http://127.0.0.1:18200/a.txt
http://127.0.0.1:18200/b.txt
http://127.0.0.1:18200/nao_existe.txt
https://127.0.0.1:18200/c.txt
http://127.0.0.1:18200/pagina.html
$ ./build/web_downloader -f lista.txt -N 2
http://127.0.0.1:18200/b.txt baixada com sucesso!
http://127.0.0.1:18200/a.txt baixada com sucesso!
http://127.0.0.1:18200/nao_existe.txt não pode ser baixada.
http://127.0.0.1:18200/pagina.html baixada com sucesso!
https://127.0.0.1:18200/c.txt não pode ser baixada.
$ ls
127_0_0_1:18200_a.txt
127_0_0_1:18200_b.txt
127_0_0_1:18200_pagina.html
lista.txt
$ ./build/web_downloader http://127.0.0.1:18100/lento.html   # Ctrl+C depois de 2 s, resposta "s"

Deseja realmente sair? (s/n) Downloads interrompidos; arquivos incompletos removidos.
$ echo $?
130
$ ls
```

O 404 e o `https://` contra um servidor só HTTP falham sem deixar arquivo. Cada download vai para `<arquivo>.parcial.<pid>` e só vira o arquivo final com `rename` se terminar bem; as mensagens são impressas pelo pai, uma por filho recolhido, então nunca saem embaralhadas.

```mermaid
flowchart TB
    IN["URL ou -f lista.txt<br/>-N máx. paralelo (padrão 4)"] --> PAI["processo pai"]
    PAI -- "fork enquanto ativos < N" --> F1["filho 1<br/>libcurl → arq.parcial.pid"]
    PAI -- "fork" --> F2["filho 2"]
    PAI -- "fork" --> FN["filho N"]
    F1 -- "resultado em arquivo temporário + exit" --> W["pai: waitpid"]
    F2 --> W
    FN --> W
    W -- "rename parcial → final" --> MSG["'url baixada com sucesso!'<br/>ou 'url não pode ser baixada.'"]
    W -- "libera vaga: próximo fork" --> PAI
    SIG["Ctrl+C (SIGINT)"] -- "handler liga flag;<br/>waitpid volta com EINTR" --> ASK{"Deseja realmente sair?"}
    ASK -- "s" --> KILL["SIGTERM nos filhos<br/>+ apaga parciais"]
    ASK -- "n" --> W
```

**Lab03 Threads — `sort_merge`** (19 inteiros, 4 threads)

```console
$ ./build/sort_merge 4 /tmp/smdemo/in19.txt /tmp/smdemo
Serao criadas 4 threads para 19 itens.
Fase Sort: sort_0.txt=4(ordenado) sort_1.txt=4(ordenado) sort_2.txt=4(ordenado) sort_3.txt=7(ordenado)
Fase Merge: arquivo final /tmp/smdemo/10.txt com 19 itens em ordem crescente
$ ls /tmp/smdemo
10.txt
20.txt
21.txt
in19.txt
sort_0.txt
sort_1.txt
sort_2.txt
sort_3.txt
$ head -5 /tmp/smdemo/10.txt
-462
-451
-441
-426
-412
```

Como 19 não é múltiplo de 4, as três primeiras threads ordenam 4 itens e a última fica com 7, como pede o lab. Os arquivos seguem a regra de nomes do lab (`20.txt`, `21.txt`, depois `10.txt`). Todo acesso a arquivo usa `open`/`read`/`write`/`close`, sem `stdio` e sem variáveis globais; cada thread abre o arquivo de entrada por conta própria, então cada uma tem seu próprio offset.

```mermaid
flowchart TB
    IN["in19.txt · 19 inteiros"] --> S0["thread 0<br/>4 itens"]
    IN --> S1["thread 1<br/>4 itens"]
    IN --> S2["thread 2<br/>4 itens"]
    IN --> S3["thread 3<br/>7 itens"]
    S0 --> F0["sort_0.txt"]
    S1 --> F1["sort_1.txt"]
    S2 --> F2["sort_2.txt"]
    S3 --> F3["sort_3.txt"]
    F0 --> M0["merge thread 0"]
    F1 --> M0
    F2 --> M1["merge thread 1"]
    F3 --> M1
    M0 --> G0["20.txt"]
    M1 --> G1["21.txt"]
    G0 --> M2["merge thread 0"]
    G1 --> M2
    M2 --> OUT["10.txt · 19 itens ordenados"]
```

## Estrutura do repositório (Parte 1 + Parte 2)

| Pasta | Aulas / Atividade | Conteúdo implementado |
|---|---|---|
| `01-inteiros/` | Aula 01 (`Atv01-inteiros`) | Conversões de base (bin/oct/dec/hex), complemento de 2, extensão de sinal, truncamento, detecção segura de overflow (`int32_t`/`uint32_t`), máscaras de bits, popcount e shift aritmético. |
| `02-ram/` | Aula 02 (`Atv02-intro-gdb`) | Detecção de endianness, byte-swap 16/32/64 bits, dump hexadecimal de memória e análise de alinhamento/padding de `struct player` (`offsetof`, versão original 48 B vs compacta 40 B). |
| `03-funcoes/` | Aulas 03–04 (`Atv03-funcoes`) | Convenção System V AMD64 e tradução de `04-funcoes-mov/ex1.o..ex5` (`mov`, `lea`, ponteiros e `cltd`/`idivl`). |
| `04-condicionais/` | Aulas 05–06 (`Atv04-condicionais-funcoes`) | Flags (`ZF`, `SF`, `CF`, `OF`), `setcc` signed vs unsigned (`setg` vs `setbe`), `05-condicionais/ex1.o..ex6.o` e exercícios combinados `06-condicionais-funcoes` (`ex1..ex4`, callee-saved `%rbx`). |
| `05-loops/` | Aula 07 (`Atv05-loops`) | Tradução de `07-loops/ex1` (`soma_2n` com `shrl` + `ja` unsigned), `07-loops/exslide` (`funcao_slide`) e algoritmos iterativos (`soma_faixa`, fatorial, MDC de Euclides). |
| `06-variaveis-locais/` | Aula 08 (`Atv06-variaveis-locais`) | Stack frame (`subq $N, %rsp`), passagem de variáveis locais por endereço (`leaq off(%rsp), %rdi`), tradução de `ex2` e `ex3` (`js` classificando `0` como positivo). |
| `07-arrays/` | Aulas 09–10 (`Atv07-arrays` + Revisão AI) | Endereçamento indexado `(%rdi, %rcx, 4)`, tradução de `09-arrays/ex1.o..ex3.o` (`soma`, `func_que_recebe_array`, `first_neg`) e exercícios de revisão da Aula 10. |
| `08-processos/` | Aula 11 (`Atv08-processos`) | `fork` com memória separada, 8 filhos sem netos, `wait` + `WEXITSTATUS`, `waitpid(WNOHANG)`, dobro/metade, 4 operações em paralelo, árvore P1–P5, N filhos do mesmo pai e contagem paralela de menores que `c`. |
| `09-exec/` | Aula 12 + simulado AF q2 | `argc`/`argv`, programa `soma`, `eh_par` (retorno −1 recuperado com cast para `char`), laço que roda `eh_par` com `fork`+`execvp` até um número negativo, e SisCoin repetido até sucesso. |
| `10-entrada-saida/` | Aula 13 (`Atv10-entrada-saida`) + revisão parte 3 | `copy_file` com buffer configurável, `O_EXCL` para não sobrescrever, permissões, `proxima_linha` para linhas de tamanho arbitrário, filtro de maiúsculas, pipe de ida e volta, `dup2` e pipeline `printf \| sort`. |
| `11-sinais/` | Aulas 14–15 + simulado AF q3 | `WIFEXITED`/`WIFSIGNALED`/`WTERMSIG` + `strsignal`, `kill`, `sigaction`, três Ctrl+C terminando pelo próprio `SIGINT`, bloqueio com `sa_mask`, `sleep` retomado e `pi_sigint`. |
| `12-threads/` | Aula 16 (`Atv11-threads`) | `pthread_create`/`pthread_join`, argumentos por `struct` no heap, retorno pelo campo da `struct`. |
| `13-sincronizacao/` | Aula 17 | `soma_global` em 4 versões: corrida, mutex por elemento, mutex por thread e somas parciais sem mutex. |
| `14-semaforos/` | Aulas 18–20 (`Atv12-barrier`) + simulado AF q1/q4 | Semáforo portátil (mutex + condvar), rendez-vous, barreira, limite de concorrência, produtor-consumidor M×N, revisão da Aula 20 parte 2 e questões 1 e 4 do simulado. |
| `labs/lab-processos/` | Lab02 Processos | `web_downloader`: URL única ou `-f`, um processo por download, limite `-N`, mensagens sem embaralhar, Ctrl+C com confirmação e limpeza, falha sem arquivo. |
| `labs/lab-threads/` | Lab03 Threads | Sort-Merge externo paralelo com E/S POSIX, divisão com resto na última thread e nomes de arquivo do lab. |
| `tests/` | Suíte automatizada | `test_shs.c` — 197 verificações (102 da Parte 1 + 95 da Parte 2) com **AddressSanitizer** e **UndefinedBehaviorSanitizer**. |

## Compilação e testes

Testado nativamente em macOS ARM64 (Apple clang, `-std=c11 -Wall -Wextra -Wpedantic`, 0 warnings; threads com `-pthread` e o downloader com `-lcurl`, que já vem no macOS). O disassembly dos binários ELF x86-64 de referência foi inspecionado com `objdump -d`.

```bash
make            # compila os 21 binários (CLIs, auxiliares e labs) em build/
make test       # compila e executa as 197 verificações (Parte 1 + Parte 2) com ASan + UBSan
make sanitize   # compila todos os binários com ASan + UBSan
make clean      # limpa build/

# rodar as demonstrações
./build/inteiros_cli
./build/ram_cli
./build/funcoes_cli
./build/condicionais_cli
./build/loops_cli
./build/locais_cli
./build/arrays_cli

# Parte 2/2
./build/processos_cli
./build/exec_cli
./build/soma 10 2.5 abc 7
./build/eh_par 10; echo $?
./build/io_cli
./build/sinais_cli
./build/tres_ctrl_c          # sem "auto": espera Ctrl+C de verdade
./build/pi_sigint pi.txt     # Ctrl+C mostra e salva o pi atual
./build/threads_cli
./build/sync_cli
./build/semaforos_cli
./build/web_downloader URL
./build/web_downloader -f lista.txt -N 2
./build/sort_merge 4 entrada.txt saida/
```

Resultado atual de `make test`: **197/197 verificações passaram** (0 warnings com `-Wall -Wextra -Wpedantic`). Os testes da Parte 2 criam processos e threads de verdade, sobem um servidor HTTP local para o downloader e conferem as ordens de sincronização repetindo cada cenário várias vezes.

## O que foi aprendido na disciplina

### Parte 1 — representação de dados e x86-64

- **Representação de inteiros:** um mesmo padrão de bits vale coisas diferentes como `signed` ou `unsigned`; complemento de 2, truncamento (ficar com os bits menos significativos) e extensão de sinal explicam conversões "estranhas" entre tipos.
- **Overflow:** somar sem checar pode estourar; dá para detectar antes, comparando com os limites do tipo, sem provocar comportamento indefinido.
- **Memória:** em little-endian o byte menos significativo fica no menor endereço; cada campo de um `struct` precisa começar em endereço múltiplo do seu alinhamento, e isso cria padding — reordenar os campos reduz o tamanho (48 B → 40 B no `player`).
- **Registradores e convenção de chamada:** na System V AMD64 os argumentos inteiros chegam em `%rdi, %rsi, %rdx, %rcx, %r8, %r9` e o retorno sai em `%rax`; ponteiros aparecem como acessos a `(%reg)`.
- **Flags e condicionais:** comparações gravam flags (`ZF`, `SF`, `CF`, `OF`) e os saltos/set condicionais dependem de o tipo ser com ou sem sinal (`setg`/`jg` vs `setbe`/`ja`) — a mesma instrução muda de sentido conforme a interpretação.
- **Laços:** são saltos para trás; reconhecer o teste (`cmpl` + salto) e a atualização revela o `while`/`for` original.
- **Pilha e variáveis locais:** a função reserva espaço com `subq $N, %rsp`, acessa locais por deslocamento a partir de `%rsp` e passa o endereço deles com `leaq`; ao terminar, devolve o espaço com `addq`.
- **Arrays:** `v[i]` vira endereçamento indexado `base(índice, escala)`, com escala igual ao tamanho do elemento (4 para `int`).
- **Engenharia reversa:** desmontar com `objdump -d`, separar prólogo/epílogo, chamadas e desvios, e reescrever em C equivalente é uma habilidade prática de leitura de código de máquina.

### Parte 2 — sistema operacional, POSIX e concorrência

- **Processos:** `fork` duplica o processo e retorna duas vezes (0 no filho, o pid do filho no pai); a partir daí as memórias são independentes, então uma variável alterada no filho não muda no pai. Um filho que não sai do laço de criação acaba criando netos.
- **Esperar filhos:** `wait`/`waitpid` recolhem o filho (evitando zumbis) e entregam um status que se lê com `WIFEXITED`, `WEXITSTATUS`, `WIFSIGNALED` e `WTERMSIG`; `WNOHANG` permite checar sem bloquear.
- **`exec`:** substitui o programa do processo e só retorna se falhar. O código de saída tem 8 bits, então −1 chega como 255 e precisa de cast para `char`.
- **E/S POSIX:** tudo é descritor de arquivo; `read` devolve 0 no fim e pode ler menos do que o pedido, e `write` pode escrever menos, então os dois ficam em laço. Buffer maior significa menos chamadas de sistema. `O_EXCL` faz o `open` falhar se o arquivo já existe.
- **Pipes e redirecionamento:** `dup2` troca para onde aponta um descritor (0, 1, 2); num pipeline o pai precisa fechar as pontas do pipe, senão o leitor nunca vê EOF.
- **Sinais:** handlers podem interromper uns aos outros; `sa_mask` bloqueia sinais durante o handler. Dentro de um handler só é seguro chamar funções async-signal-safe, então o padrão usado é o handler só marcar uma flag `volatile sig_atomic_t`. Sinais interrompem `sleep` e `wait` (`EINTR`).
- **Threads:** compartilham memória, cada uma com sua pilha; argumentos precisam viver no heap, e a ordem de execução não é controlável. Sem join, o processo pode terminar antes das threads.
- **Corrida de dados e mutex:** `soma = soma + x` é leitura, soma e escrita; outra thread pode entrar no meio. O mutex protege a região crítica, mas custa caro — reduzir o número de locks (soma local por thread) mantém a correção e o desempenho.
- **Semáforos:** servem para ordenar o progresso das threads (rendez-vous, barreira, limite de simultaneidade, produtor-consumidor), não só para exclusão mútua. No macOS `sem_init` não funciona, então o semáforo foi feito com mutex e variável de condição, com a mesma semântica de `wait`/`post`.
- **Labs:** juntam tudo — processos + `libcurl` + sinais + arquivos POSIX no downloader; threads + arquivos POSIX + divisão de trabalho no Sort-Merge.
