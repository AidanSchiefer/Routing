Aidan Schiefer - CSCI471 Routing Project

When testing stdin input for the program, I ran both for example:

1. printf '10.1.5.130\n192.0.2.1\n' | ./router -c interfaces.txt -r routes.txt

2. ./router -c interfaces.txt -r routes.txt << 'EOF'
# Random "comment" for testing
10.0.0.5
EOF 