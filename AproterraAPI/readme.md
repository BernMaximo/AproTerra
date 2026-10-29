## Executar a API

1. Crie e ative um ambiente virtual:

   ```powershell
   python -m venv venv
   .\venv\Scripts\Activate.ps1
   ```

   Se o PowerShell bloquear a ativação, execute:

   ```powershell
   Set-ExecutionPolicy -ExecutionPolicy RemoteSigned -Scope CurrentUser
   ```

2. Instale as dependências:

   ```powershell
   pip install -r requirements.txt
   ```

3. Configure a conexão MariaDB em `config.py` e crie o banco de dados
   configurado ali, caso ainda não exista.

4. Inicie a API:

   ```powershell
   python app.py
   ```

Na inicialização, `DadosModel` cria a tabela `dados` se ela ainda não existir.
Ela contém os campos usados pelo endpoint `/dados` e um campo `criado_em`
preenchido automaticamente. Os dados existentes não são alterados.