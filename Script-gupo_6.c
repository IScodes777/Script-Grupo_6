#if defined(_WIN32) || defined(_WIN64)
    #define OS_WINDOWS 1
    #ifndef _WIN32_WINNT
        #define _WIN32_WINNT 0x0601
    #endif
    #include <windows.h>
#else
    #define OS_WINDOWS 0
    #define _POSIX_C_SOURCE 199309L
    #include <time.h>
    #include <sys/utsname.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

static double agora_seg(void) {
#if OS_WINDOWS
    static LARGE_INTEGER freq = {0};
    LARGE_INTEGER counter;
    if (freq.QuadPart == 0) {
        QueryPerformanceFrequency(&freq);
    }
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart / (double)freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
#endif
}

/* Garante que virgulas, quebras de linha e separadores nao quebrem o CSV */
static void limpar_texto_csv(char *s) {
    for (size_t i = 0; s[i] != '\0'; i++) {
        char c = s[i];
        if (c == ',' || c == ';' || c == '\n' || c == '\r' || c == '\t' || c == '/') {
            s[i] = '_';
        }
    }
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '_')) {
        s[--len] = '\0';
    }
}

static void limpar_nome_arquivo(char *s) {
    for (size_t i = 0; s[i] != '\0'; i++) {
        char c = s[i];
        int ok = (c >= 'a' && c <= 'z') ||
                 (c >= 'A' && c <= 'Z') ||
                 (c >= '0' && c <= '9') ||
                 c == '-' || c == '_';
        if (!ok) {
            s[i] = '_';
        }
    }
    if (s[0] == '\0') {
        snprintf(s, 8, "maquina");
    }
}

static void detectar_sistema_e_host(char *hostname, size_t tam_host,
                                   char *kernel_info, size_t tam_kern) {
    snprintf(hostname, tam_host, "maquina_local");
    snprintf(kernel_info, tam_kern, "SO_Desconhecido");

#if OS_WINDOWS
    DWORD tam_buf = (DWORD)tam_host;
    if (GetComputerNameExA(ComputerNameDnsHostname, hostname, &tam_buf) && hostname[0] != '\0') {
        limpar_texto_csv(hostname);
    } else {
        const char *env_host = getenv("COMPUTERNAME");
        if (env_host && env_host[0] != '\0') {
            snprintf(hostname, tam_host, "%s", env_host);
            limpar_texto_csv(hostname);
        }
    }

    SYSTEM_INFO si;
    GetNativeSystemInfo(&si);
    const char *arq = (si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64) ? "x64" :
                      (si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_ARM64) ? "ARM64" : "x86";
    snprintf(kernel_info, tam_kern, "Windows_%s", arq);
    limpar_texto_csv(kernel_info);
#else
    struct utsname info_sis;
    if (uname(&info_sis) == 0) {
        snprintf(hostname, tam_host, "%s", info_sis.nodename);
        limpar_texto_csv(hostname);
        snprintf(kernel_info, tam_kern, "%s %s", info_sis.sysname, info_sis.release);
        limpar_texto_csv(kernel_info);
    }
#endif
}

/* Procura o modelo da CPU e a frequencia em GHz no Linux ou Windows */
static double detectar_hardware(char *cpu_modelo, size_t tam_modelo) {
    snprintf(cpu_modelo, tam_modelo, "CPU_Desconhecida");
    double freq_ghz = 0.0;

#if OS_WINDOWS
    HKEY hKey;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE,
                      "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",
                      0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        char nome_buf[256];
        DWORD tam_nome = sizeof(nome_buf);
        DWORD tipo = 0;
        if (RegQueryValueExA(hKey, "ProcessorNameString", NULL, &tipo,
                             (LPBYTE)nome_buf, &tam_nome) == ERROR_SUCCESS && nome_buf[0] != '\0') {
            nome_buf[sizeof(nome_buf) - 1] = '\0';
            snprintf(cpu_modelo, tam_modelo, "%s", nome_buf);
            limpar_texto_csv(cpu_modelo);
        }

        DWORD mhz = 0;
        DWORD tam_mhz = sizeof(mhz);
        if (RegQueryValueExA(hKey, "~MHz", NULL, &tipo,
                             (LPBYTE)&mhz, &tam_mhz) == ERROR_SUCCESS && mhz > 0) {
            freq_ghz = (double)mhz / 1000.0;
        }
        RegCloseKey(hKey);
    }

    if (strcmp(cpu_modelo, "CPU_Desconhecida") == 0) {
        const char *env_cpu = getenv("PROCESSOR_IDENTIFIER");
        if (env_cpu && env_cpu[0] != '\0') {
            snprintf(cpu_modelo, tam_modelo, "%s", env_cpu);
            limpar_texto_csv(cpu_modelo);
        }
    }
#else
    FILE *f_max = fopen("/sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_max_freq", "r");
    if (f_max) {
        long khz = 0;
        if (fscanf(f_max, "%ld", &khz) == 1 && khz > 0) {
            freq_ghz = (double)khz / 1e6;
        }
        fclose(f_max);
    }

    FILE *fp = fopen("/proc/cpuinfo", "r");
    if (fp) {
        char linha[512];
        int achou_modelo = 0;
        while (fgets(linha, sizeof(linha), fp) != NULL) {
            if (!achou_modelo && strncmp(linha, "model name", 10) == 0) {
                char *sep = strchr(linha, ':');
                if (sep) {
                    sep++;
                    while (*sep == ' ' || *sep == '\t') sep++;
                    snprintf(cpu_modelo, tam_modelo, "%s", sep);
                    limpar_texto_csv(cpu_modelo);
                    achou_modelo = 1;
                }
            }
            if (freq_ghz <= 0.0 && strncmp(linha, "cpu MHz", 7) == 0) {
                char *sep = strchr(linha, ':');
                if (sep) {
                    double mhz = atof(sep + 1);
                    if (mhz > 0.0) {
                        freq_ghz = mhz / 1000.0;
                    }
                }
            }
        }
        fclose(fp);
    }
#endif

    if (freq_ghz <= 0.1) {
        freq_ghz = 3.00;
    }

    return freq_ghz;
}

static int cmp_int(const void *a, const void *b) {
    int ia = *(const int *)a;
    int ib = *(const int *)b;
    return (ia > ib) - (ia < ib);
}

static void baralhar(int *v, size_t n, unsigned int seed) {
    srand(seed);
    for (size_t i = n - 1; i > 0; i--) {
        size_t j = (size_t)(rand() % (int)(i + 1));
        int tmp = v[i];
        v[i] = v[j];
        v[j] = tmp;
    }
}

static volatile uint64_t sink = 0;

/*
- modo 0: ordenado, sem cadeia de dependencia forte no acumulador
- modo 1: embaralhado, sem cadeia de dependencia forte no acumulador
- modo 2: ordenado, com cadeia de dependencia aritmetica entre iteracoes
- modo 3: embaralhado, com cadeia de dependencia aritmetica entre iteracoes
 */
static double executar_medicao(const int *dados, size_t n, int limiar, int modo) {
    uint64_t soma = 0;
    volatile int lim = limiar;

    double t0 = agora_seg();

    if (modo == 0 || modo == 1) {
        for (size_t i = 0; i < n; i++) {
            if (dados[i] < lim) {
                soma += 1u;
            } else {
                soma += 2u;
            }
        }
    } else {
        uint64_t dep = 1u;
        for (size_t i = 0; i < n; i++) {
            uint64_t val = (uint64_t)dados[i];
            if (dados[i] < lim) {
                dep = (dep * 1664525u) + val + 1013904223u;
            } else {
                dep = ((dep << 5) | (dep >> 27)) ^ (val * 2654435761u);
            }
            soma += dep;
        }
    }

    double t1 = agora_seg();
    sink ^= soma;
    return t1 - t0;
}

static void calc_media_dp(const double *vals, int n, double *media, double *dp) {
    double s = 0.0;
    for (int i = 0; i < n; i++) s += vals[i];
    *media = s / (double)n;

    if (n < 2) {
        *dp = 0.0;
        return;
    }
    double sq = 0.0;
    for (int i = 0; i < n; i++) {
        double d = vals[i] - *media;
        sq += d * d;
    }
    *dp = sqrt(sq / (double)(n - 1));
}

int main(int argc, char **argv) {
    char hostname[128];
    char kernel_info[192];
    char cpu_modelo[256];

    detectar_sistema_e_host(hostname, sizeof(hostname), kernel_info, sizeof(kernel_info));
    double freq_ghz = detectar_hardware(cpu_modelo, sizeof(cpu_modelo));

    char id_maquina[128];
    snprintf(id_maquina, sizeof(id_maquina), "%s", (argc >= 2) ? argv[1] : hostname);
    limpar_nome_arquivo(id_maquina);

    if (argc >= 3) {
        double freq_arg = atof(argv[2]);
        if (freq_arg > 0.0) freq_ghz = freq_arg;
    }
    size_t n = (argc >= 4) ? (size_t)strtoull(argv[3], NULL, 10) : 1000000ULL;
    if (n == 0) n = 1000000ULL;

    int reps = (argc >= 5) ? atoi(argv[4]) : 15;
    if (reps < 10) reps = 10;
    if (reps > 100) reps = 100;

    double freq_hz = freq_ghz * 1e9;

    char arq_bruto[256];
    char arq_resumo[256];
    snprintf(arq_bruto, sizeof(arq_bruto), "dados_brutos_%s.csv", id_maquina);
    snprintf(arq_resumo, sizeof(arq_resumo), "resumo_estatistico_%s.csv", id_maquina);

    printf("=== EXPERIMENTO PIPELINE & PREVISAO DE DESVIOS ===\n");
    printf("Maquina     : %s\n", id_maquina);
    printf("Sistema     : %s\n", kernel_info);
    printf("CPU         : %s\n", cpu_modelo);
    printf("Clock usado : %.3f GHz\n", freq_ghz);
    printf("Elementos   : %zu | Repeticoes: %d\n\n", n, reps);

    int *base = malloc(n * sizeof(int));
    int *ord = malloc(n * sizeof(int));
    int *emb = malloc(n * sizeof(int));
    if (!base || !ord || !emb) {
        perror("malloc");
        free(base);
        free(ord);
        free(emb);
        return 1;
    }

    srand(42);
    for (size_t i = 0; i < n; i++) {
        base[i] = rand() % 1000;
    }

    memcpy(ord, base, n * sizeof(int));
    qsort(ord, n, sizeof(int), cmp_int);

    memcpy(emb, base, n * sizeof(int));
    baralhar(emb, n, 12345u);

    int limiares[6] = {0, 100, 250, 500, 750, 1000};
    const char *nomes_modo[4] = {
        "ordenado_sem_dep",
        "embaralhado_sem_dep",
        "ordenado_com_dep",
        "embaralhado_com_dep"
    };

    FILE *f_bruto = fopen(arq_bruto, "w");
    FILE *f_resumo = fopen(arq_resumo, "w");
    if (!f_bruto || !f_resumo) {
        perror("fopen");
        if (f_bruto) fclose(f_bruto);
        if (f_resumo) fclose(f_resumo);
        free(base);
        free(ord);
        free(emb);
        return 1;
    }

    fprintf(f_bruto, "id_maquina,cpu_modelo,kernel,freq_ghz,limiar,pct_abaixo,modo,repeticao,tempo_s,ciclos_por_iter\n");
    fprintf(f_resumo, "id_maquina,cpu_modelo,freq_ghz,pct_abaixo,modo,tempo_media_s,tempo_dp_s,ciclos_media,ciclos_dp,penalidade_ciclos_vs_ord,razao_emb_vs_ord\n");

    double medias_ciclos[6][4];
    double tempos_rep[100];
    double ciclos_rep[100];

    for (int l = 0; l < 6; l++) {
        int lim = limiares[l];
        int pct = lim / 10;

        for (int modo = 0; modo < 4; modo++) {
            const int *vet = (modo == 0 || modo == 2) ? ord : emb;

            /* Aquecimento (warm-up) */
            (void)executar_medicao(vet, n, lim, modo);

            for (int r = 0; r < reps; r++) {
                double dt = executar_medicao(vet, n, lim, modo);
                double c_iter = (dt * freq_hz) / (double)n;

                tempos_rep[r] = dt;
                ciclos_rep[r] = c_iter;

                fprintf(f_bruto, "%s,%s,%s,%.3f,%d,%d,%s,%d,%.9f,%.6f\n",
                        id_maquina, cpu_modelo, kernel_info, freq_ghz,
                        lim, pct, nomes_modo[modo], r + 1, dt, c_iter);
            }

            double t_med, t_dp, c_med, c_dp;
            calc_media_dp(tempos_rep, reps, &t_med, &t_dp);
            calc_media_dp(ciclos_rep, reps, &c_med, &c_dp);
            medias_ciclos[l][modo] = c_med;

            double penalidade = 0.0;
            double razao = 1.0;
            if (modo == 1) {
                penalidade = c_med - medias_ciclos[l][0];
                razao = (medias_ciclos[l][0] > 0.0) ? (c_med / medias_ciclos[l][0]) : 1.0;
            } else if (modo == 3) {
                penalidade = c_med - medias_ciclos[l][2];
                razao = (medias_ciclos[l][2] > 0.0) ? (c_med / medias_ciclos[l][2]) : 1.0;
            }

            fprintf(f_resumo, "%s,%s,%.3f,%d,%s,%.9f,%.9f,%.6f,%.6f,%.6f,%.4f\n",
                    id_maquina, cpu_modelo, freq_ghz, pct, nomes_modo[modo],
                    t_med, t_dp, c_med, c_dp, penalidade, razao);
        }

        printf("Pct %3d%% -> SemDep (Ord: %.3f | Emb: %.3f | Pen: %+.3f) | "
               "ComDep (Ord: %.3f | Emb: %.3f | Pen: %+.3f)\n",
               pct,
               medias_ciclos[l][0], medias_ciclos[l][1], medias_ciclos[l][1] - medias_ciclos[l][0],
               medias_ciclos[l][2], medias_ciclos[l][3], medias_ciclos[l][3] - medias_ciclos[l][2]);
    }

    fclose(f_bruto);
    fclose(f_resumo);
    free(base);
    free(ord);
    free(emb);

    printf("\nConcluido! Arquivos gerados:\n");
    printf("1. %s\n", arq_bruto);
    printf("2. %s\n", arq_resumo);
    return 0;
}
