FROM ubuntu:24.04

RUN apt-get update && apt-get install -y libcurl4

COPY app /usr/local/bin/app
RUN chmod +x /usr/local/bin/app

CMD ["/usr/local/bin/app"]
