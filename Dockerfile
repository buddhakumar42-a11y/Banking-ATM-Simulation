FROM gcc:14
WORKDIR /app
COPY server.c .
RUN gcc -std=c11 -O2 -Wall -Wextra -D_GNU_SOURCE server.c -o abc-bank
ENV PORT=8080
EXPOSE 8080
CMD ["./abc-bank"]
