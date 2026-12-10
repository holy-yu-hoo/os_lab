сервис голосовалки на python с websocket - долгие соединения сервера с вебстраницей
они позволяют менять на страницах данные динамически
когда на сервер приходит голос, сообщение отправляется на все страницы, через redis

launch:  docker compose up --build --scale web=3
Follow: http://localhost:8080


test:
curl -X POST -d "vote=pear" localhost:8080/vote/
for i in 1 2 3 4; do curl -s localhost:8080/stats/; echo; done
