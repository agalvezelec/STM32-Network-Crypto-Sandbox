import socket
from datetime import datetime

def start_server():
    host = '0.0.0.0'  # Escucha en todas las interfaces
    port = 12345
    
    # Crear el socket TCP/IP
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    # Reutilizar el puerto si se cierra inesperadamente
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    
    try:
        s.bind((host, port))
        s.listen(5)
        print(f"[{datetime.now().strftime('%H:%M:%S')}] Servidor iniciado en el puerto {port}")
        print("Esperando conexión del STM32...")
        
        while True:
            try:
                conn, addr = s.accept()
                print(f"\n[{datetime.now().strftime('%H:%M:%S')}] ¡Conectado por {addr}!")
                
                with conn:
                    while True:
                        data = conn.recv(1024)
                        if not data:
                            print(f"[{datetime.now().strftime('%H:%M:%S')}] El cliente cerró la conexión.")
                            break
                        
                        timestamp = datetime.now().strftime('%H:%M:%S.%f')[:-3]
                        # Intentamos decodificar, si falla mostramos los bytes puros
                        try:
                            msg = data.decode('utf-8').strip()
                        except UnicodeDecodeError:
                            msg = f"Bytes: {data.hex()}"
                            
                        print(f"[{timestamp}] Recibido: {msg}")
                        
            except ConnectionResetError:
                print(f"[{datetime.now().strftime('%H:%M:%S')}] Error: Conexión reiniciada (el STM32 se ha reseteado).")
            except Exception as e:
                print(f"[{datetime.now().strftime('%H:%M:%S')}] Error inesperado: {e}")
            
            print("Esperando nueva conexión...")

    except Exception as e:
        print(f"No se pudo iniciar el servidor: {e}")
    finally:
        s.close()

if __name__ == "__main__":
    start_server()
