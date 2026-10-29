from flask import Flask, request, jsonify, render_template
import mariadb
from config import DB_CONFIG
from models import DadosModel

app = Flask(__name__)

@app.route('/')
def home():
    return render_template('index.html')

@app.route('/dados', methods=['GET'])
def listar_dados():
    try:
        conn = mariadb.connect(**DB_CONFIG)
        cursor = conn.cursor(dictionary=True)
        cursor.execute("SELECT * FROM dados ORDER BY id DESC LIMIT 10")
        resultados = cursor.fetchall()
        return jsonify(resultados)
    except mariadb.Error as e:
        return jsonify({'erro': str(e)}), 500
    finally:
        if 'cursor' in locals(): cursor.close()
        if 'conn' in locals(): conn.close()

@app.route('/dados', methods=['POST'])
def receber_dados():
    data = request.get_json()
    
    if not data:
        return jsonify({"erro": "JSON inválido ou ausente"}), 400

    campos = ['umidade_ar', 'umidade_solo', 'vento', 'chuva', 'temperatura']
    if not all(campo in data for campo in campos):
        return jsonify({"erro": "Dados incompletos. Todos os campos são obrigatórios."}), 400

    try:
        conn = mariadb.connect(**DB_CONFIG)
        cursor = conn.cursor()

        cursor.execute("""
            INSERT INTO dados (umidade_ar, umidade_solo, vento, chuva, temperatura)
            VALUES (?, ?, ?, ?, ?)
        """, (
            data['umidade_ar'],
            data['umidade_solo'],
            data['vento'],
            data['chuva'],
            data['temperatura']
        ))

        conn.commit()
        return jsonify({"mensagem": "Dados inseridos com sucesso"}), 200

    except mariadb.Error as e:
        print("Erro ao inserir no banco:", e)
        return jsonify({"erro": str(e)}), 500
    finally:
        if 'cursor' in locals(): cursor.close()
        if 'conn' in locals(): conn.close()

if __name__ == '__main__':
    DadosModel.create_table()
    app.run(host='0.0.0.0', port=5000, debug=True)