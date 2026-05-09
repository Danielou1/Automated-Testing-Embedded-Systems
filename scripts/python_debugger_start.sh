# run this file in the astfes-pc docker container inside the project root
# first argument is the python file to be executed
# in vscode launch remote: python_debugger_attach with the same port number listed in this file
# source: https://github.com/microsoft/debugpy/issues/1807

/opt/venv/bin/python3 -Xfrozen_modules=off -m debugpy --listen 0.0.0.0:3333   --wait-for-client   --configure-subProcess true $1 --flag --with=argument
