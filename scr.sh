    #!/bin/bash
    mkdir -p ./testdir
    cd testdir

    mkdir -p sub
    echo "hello" > a.txt
    echo "hello" > b.txt
    echo "hello" > sub/c.txt


    echo "world" > x.txt
    echo "world" > sub/y.txt


    echo "unique" > uniq.txt

    touch empty1 empty2

    echo "secret" > noperm.txt
    chmod 000 noperm.txt


    echo "trap" > a.txt_hl