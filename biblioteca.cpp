#include <opencv2/opencv.hpp>
#include <iostream>
#include <chrono>
#include <thread>
#include <vector>

class CameraApp {
private:
    cv::VideoCapture cap;
    int camera_index;
    bool is_running;
    double fps;
    int frame_width;
    int frame_height;

public:
    CameraApp(int index = 0) : camera_index(index), is_running(false), fps(0), frame_width(0), frame_height(0) {}

    bool initialize() {
        std::cout << "Tentando abrir câmera com diferentes backends..." << std::endl;
        
        // Tentar diferentes métodos de abertura
        std::vector<std::string> methods = {
            "Direct V4L2",
            "GStreamer",
            "FFMPEG"
        };
        
        for (int i = 0; i < methods.size(); i++) {
            std::cout << "Tentando método: " << methods[i] << std::endl;
            
            if (i == 0) {
                // Tentar abrir com V4L2 diretamente
                cap.open(camera_index, cv::CAP_V4L2);
            } else if (i == 1) {
                // Tentar com GStreamer
                cap.open(camera_index, cv::CAP_GSTREAMER);
            } else {
                // Tentar com FFMPEG
                cap.open(camera_index, cv::CAP_FFMPEG);
            }
            
            if (cap.isOpened()) {
                std::cout << "Sucesso com método: " << methods[i] << std::endl;
                break;
            } else {
                std::cout << "Falha com método: " << methods[i] << std::endl;
            }
        }

        if (!cap.isOpened()) {
            std::cerr << "Tentando método fallback..." << std::endl;
            // Última tentativa com backend automático
            cap.open(camera_index);
        }

        if (!cap.isOpened()) {
            std::cerr << "ERRO: Não foi possível abrir nenhuma câmera!" << std::endl;
            std::cerr << "Câmeras disponíveis:" << std::endl;
            listAvailableCameras();
            return false;
        }

        // Configurar propriedades da câmera de forma mais simples
        cap.set(cv::CAP_PROP_FRAME_WIDTH, 640);
        cap.set(cv::CAP_PROP_FRAME_HEIGHT, 480);
        cap.set(cv::CAP_PROP_FPS, 30);

        // Obter propriedades da câmera
        frame_width = cap.get(cv::CAP_PROP_FRAME_WIDTH);
        frame_height = cap.get(cv::CAP_PROP_FRAME_HEIGHT);
        fps = cap.get(cv::CAP_PROP_FPS);

        std::cout << "Câmera inicializada com sucesso!" << std::endl;
        std::cout << "Resolução: " << frame_width << "x" << frame_height << std::endl;
        std::cout << "FPS: " << fps << std::endl;
        std::cout << "\nControles:" << std::endl;
        std::cout << "ESC - Sair" << std::endl;
        std::cout << "S - Tirar screenshot" << std::endl;
        std::cout << "G - Alternar modo escala de cinza" << std::endl;
        std::cout << "B - Alternar blur" << std::endl;
        std::cout << "C - Alternar detecção de contornos" << std::endl;

        return true;
    }

    void listAvailableCameras() {
        std::cout << "Procurando câmeras disponíveis..." << std::endl;
        
        for (int i = 0; i < 10; i++) {
            cv::VideoCapture test_cap;
            
            // Tentar com V4L2 primeiro
            test_cap.open(i, cv::CAP_V4L2);
            
            if (!test_cap.isOpened()) {
                // Tentar com backend padrão
                test_cap.open(i);
            }
            
            if (test_cap.isOpened()) {
                std::cout << "Câmera encontrada no índice: " << i << std::endl;
                int width = test_cap.get(cv::CAP_PROP_FRAME_WIDTH);
                int height = test_cap.get(cv::CAP_PROP_FRAME_HEIGHT);
                std::cout << "  Resolução: " << width << "x" << height << std::endl;
                test_cap.release();
            }
        }
    }

    void run() {
        if (!cap.isOpened()) {
            std::cerr << "Câmera não inicializada!" << std::endl;
            return;
        }

        is_running = true;
        cv::Mat frame, processed_frame;
        auto start_time = std::chrono::steady_clock::now();
        int frame_count = 0;
        double actual_fps = 0;

        // Configurações
        bool gray_mode = false;
        bool blur_mode = false;
        bool contour_mode = false;

        std::cout << "Iniciando captura..." << std::endl;

        while (is_running) {
            // Capturar frame
            if (!cap.read(frame)) {
                std::cerr << "Erro ao capturar frame! Tentando reconectar..." << std::endl;
                std::this_thread::sleep_for(std::chrono::seconds(1));
                
                // Tentar reconectar
                cap.release();
                cap.open(camera_index, cv::CAP_V4L2);
                if (!cap.isOpened()) {
                    std::cerr << "Falha ao reconectar. Encerrando." << std::endl;
                    break;
                }
                continue;
            }

            // Processar frame
            processed_frame = frame.clone();

            // Aplicar modos de processamento
            if (gray_mode) {
                cv::cvtColor(processed_frame, processed_frame, cv::COLOR_BGR2GRAY);
                cv::cvtColor(processed_frame, processed_frame, cv::COLOR_GRAY2BGR);
            }

            if (blur_mode) {
                cv::GaussianBlur(processed_frame, processed_frame, cv::Size(15, 15), 0);
            }

            if (contour_mode) {
                cv::Mat gray, canny_output;
                cv::cvtColor(processed_frame, gray, cv::COLOR_BGR2GRAY);
                cv::Canny(gray, canny_output, 100, 200);
                
                // Encontrar contornos
                std::vector<std::vector<cv::Point>> contours;
                cv::findContours(canny_output, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
                
                // Desenhar contornos
                cv::drawContours(processed_frame, contours, -1, cv::Scalar(0, 255, 0), 2);
            }

            // Calcular FPS atual
            frame_count++;
            auto current_time = std::chrono::steady_clock::now();
            auto elapsed_time = std::chrono::duration_cast<std::chrono::seconds>(current_time - start_time).count();
            
            if (elapsed_time >= 1) {
                actual_fps = frame_count / elapsed_time;
                frame_count = 0;
                start_time = current_time;
            }

            // Adicionar informações na imagem
            std::string status_text = "FPS: " + std::to_string(static_cast<int>(actual_fps));
            cv::putText(processed_frame, status_text, cv::Point(10, 30), 
                       cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(0, 255, 0), 2);

            // Mostrar modos ativos
            std::string modes;
            if (gray_mode) modes += "GRAY ";
            if (blur_mode) modes += "BLUR ";
            if (contour_mode) modes += "CONTOURS ";
            
            if (!modes.empty()) {
                cv::putText(processed_frame, "Modos: " + modes, cv::Point(10, 60), 
                           cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 0, 255), 1);
            }

            // Exibir frame
            cv::imshow("Camera Feed - Press ESC to exit", processed_frame);

            // Processar teclas
            int key = cv::waitKey(1) & 0xFF;
            switch (key) {
                case 27: // ESC
                    is_running = false;
                    break;
                case 's':
                case 'S':
                    saveScreenshot(processed_frame);
                    break;
                case 'g':
                case 'G':
                    gray_mode = !gray_mode;
                    std::cout << "Modo escala de cinza: " << (gray_mode ? "ON" : "OFF") << std::endl;
                    break;
                case 'b':
                case 'B':
                    blur_mode = !blur_mode;
                    std::cout << "Modo blur: " << (blur_mode ? "ON" : "OFF") << std::endl;
                    break;
                case 'c':
                case 'C':
                    contour_mode = !contour_mode;
                    std::cout << "Modo contornos: " << (contour_mode ? "ON" : "OFF") << std::endl;
                    break;
            }
        }

        // Liberar recursos
        cap.release();
        cv::destroyAllWindows();
        std::cout << "Câmera liberada. Programa encerrado." << std::endl;
    }

private:
    void saveScreenshot(const cv::Mat& frame) {
        // Gerar nome de arquivo com timestamp
        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        char filename[100];
        std::strftime(filename, sizeof(filename), "screenshot_%Y%m%d_%H%M%S.png", std::localtime(&time));
        
        // Salvar imagem
        if (cv::imwrite(filename, frame)) {
            std::cout << "Screenshot salva como: " << filename << std::endl;
        } else {
            std::cerr << "Erro ao salvar screenshot!" << std::endl;
        }
    }
};

int main(int argc, char** argv) {
    int camera_index = 0;
    
    // Verificar se foi passado um índice de câmera como argumento
    if (argc > 1) {
        camera_index = std::atoi(argv[1]);
    }

    std::cout << "Iniciando aplicação de câmera..." << std::endl;
    std::cout << "Usando câmera com índice: " << camera_index << std::endl;

    CameraApp app(camera_index);
    
    if (app.initialize()) {
        app.run();
    } else {
        std::cerr << "\n--- SOLUÇÃO DE PROBLEMAS ---" << std::endl;
        std::cerr << "1. Verifique se a câmera está conectada" << std::endl;
        std::cerr << "2. Execute no terminal: ls /dev/video*" << std::endl;
        std::cerr << "3. Teste com: ffplay /dev/video0" << std::endl;
        std::cerr << "4. Instale: sudo apt install v4l-utils" << std::endl;
        std::cerr << "5. Tente outros índices: ./camera_app 1, ./camera_app 2, etc." << std::endl;
        
        return 1;
    }

    return 0;
}