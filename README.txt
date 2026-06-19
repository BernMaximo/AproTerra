# ativar ambiente virtual
source venv/bin/activate

# iniciar app.py
./venv/bin/python app.py


#ativar mariaDB
sudo systemctl start mariadb

#abrir mariaDB
mariadb -u root -p
