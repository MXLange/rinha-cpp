# Etapa 1: Build
FROM ubuntu:24.04 AS builder

# Instala dependências para build
RUN apt-get update && apt-get install -y \
    build-essential \
    g++ \
    curl \
    libcurl4-openssl-dev \
    pkg-config \
    cmake \
    && rm -rf /var/lib/apt/lists/*

# Copia arquivos fonte e Makefile
WORKDIR /app
COPY . .

# Build otimizada com flags -O3 -march=native -flto -fno-omit-frame-pointer -DNDEBUG
RUN make clean && make

# Etapa 2: Runtime mínimo
FROM ubuntu:24.04

# Instala runtime mínimo (libcurl)
RUN apt-get update && apt-get install -y libcurl4 curl && rm -rf /var/lib/apt/lists/*

# Copia binário otimizado da etapa de build
COPY --from=builder /app/app /usr/local/bin/app

RUN chmod +x /usr/local/bin/app

CMD ["/usr/local/bin/app"]
