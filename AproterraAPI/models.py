import mariadb

from config import DB_CONFIG


class DadosModel:
    @staticmethod
    def create_table():
        conn = None
        cursor = None

        try:
            conn = mariadb.connect(**DB_CONFIG)
            cursor = conn.cursor()
            cursor.execute("""
                CREATE TABLE IF NOT EXISTS dados (
                    id INT NOT NULL AUTO_INCREMENT,
                    umidade_ar DOUBLE NOT NULL,
                    umidade_solo DOUBLE NOT NULL,
                    vento DOUBLE NOT NULL,
                    chuva DOUBLE NOT NULL,
                    temperatura DOUBLE NOT NULL,
                    criado_em TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
                    PRIMARY KEY (id)
                ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4
            """)
            conn.commit()
        finally:
            try:
                if cursor is not None:
                    cursor.close()
            finally:
                if conn is not None:
                    conn.close()
