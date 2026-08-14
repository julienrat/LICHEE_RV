#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <chrono>
#include <functional>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include <signal.h>
#include <algorithm>
#include "core/cvi_tdl_types_mem_internal.h"
#include "core/utils/vpss_helper.h"
#include "cvi_tdl.h"
#include "cvi_tdl_media.h"

#include <opencv2/core/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>

#include "MJPEGWriter.h"

#define MODEL_SCALE 0.0039216
#define MODEL_MEAN 0.0
#define MODEL_CLASS_CNT 6
#define MODEL_THRESH 0.2
#define MODEL_NMS_THRESH 0.2

volatile uint8_t interrupted = 0;

void interrupt_handler(int signum)
{
    printf("Signal: %d\n", signum);
    interrupted = 1;
}

// Configuration des prétraitements et algorithmes YOLOv8
CVI_S32 init_param(const cvitdl_handle_t tdl_handle)
{
    YoloPreParam preprocess_cfg =
        CVI_TDL_Get_YOLO_Preparam(tdl_handle, CVI_TDL_SUPPORTED_MODEL_YOLOV8_DETECTION);

    for (int i = 0; i < 3; i++)
    {
        preprocess_cfg.factor[i] = MODEL_SCALE;
        preprocess_cfg.mean[i] = MODEL_MEAN;
    }
    preprocess_cfg.format = PIXEL_FORMAT_RGB_888_PLANAR;

    CVI_S32 ret = CVI_TDL_Set_YOLO_Preparam(tdl_handle, CVI_TDL_SUPPORTED_MODEL_YOLOV8_DETECTION, preprocess_cfg);
    if (ret != CVI_SUCCESS)
    {
        printf("Can not set yolov8 preprocess parameters %#x\n", ret);
        return ret;
    }

    YoloAlgParam yolov8_param =
        CVI_TDL_Get_YOLO_Algparam(tdl_handle, CVI_TDL_SUPPORTED_MODEL_YOLOV8_DETECTION);
    yolov8_param.cls = MODEL_CLASS_CNT;

    ret = CVI_TDL_Set_YOLO_Algparam(tdl_handle, CVI_TDL_SUPPORTED_MODEL_YOLOV8_DETECTION, yolov8_param);
    if (ret != CVI_SUCCESS)
    {
        printf("Can not set yolov8 algorithm parameters %#x\n", ret);
        return ret;
    }

    CVI_TDL_SetModelThreshold(tdl_handle, CVI_TDL_SUPPORTED_MODEL_YOLOV8_DETECTION, MODEL_THRESH);
    CVI_TDL_SetModelNmsThreshold(tdl_handle, CVI_TDL_SUPPORTED_MODEL_YOLOV8_DETECTION, MODEL_NMS_THRESH);

    printf("yolov8 algorithm parameters setup success!\n");
    return ret;
}

int main(int argc, char *argv[])
{
    signal(SIGINT, interrupt_handler);
    
    if (argc < 2) {
        printf("Usage: %s <model_path>\n", argv[0]);
        return -1;
    }

    MJPEGWriter test(7777);

    cv::VideoCapture cap;
    cv::Mat bgr;

    cap.open(0);
    cap.set(cv::CAP_PROP_FRAME_WIDTH, 640);
    cap.set(cv::CAP_PROP_FRAME_HEIGHT, 480);
    cap >> bgr;

    test.write(bgr);
    test.start();

    VIDEO_FRAME_INFO_S *frame_ptr = (VIDEO_FRAME_INFO_S *)cap.image_ptr;

    CVI_S32 ret;

    cvitdl_handle_t tdl_handle = NULL;
    ret = CVI_TDL_CreateHandle(&tdl_handle);
    if (ret != CVI_SUCCESS)
    {
        printf("Create tdl handle failed with %#x!\n", ret);
        return ret;
    }

    cap >> bgr;
    VIDEO_FRAME_INFO_S frame = *frame_ptr;

    ret = init_param(tdl_handle);
    ret = CVI_TDL_OpenModel(tdl_handle, CVI_TDL_SUPPORTED_MODEL_YOLOV8_DETECTION, argv[1]);

    if (ret != CVI_SUCCESS)
    {
        printf("Open model failed with %#x!\n", ret);
        return ret;
    }

    // Définition des 6 classes et des couleurs associées (BGR)
    const std::vector<std::string> class_names = {
        "champignon", // 0
        "chorizo",    // 1
        "fromage",    // 2
        "jambon",     // 3
        "poivron",    // 4
        "tomate"      // 5
    };
    
    const std::vector<cv::Scalar> class_colors = {
        cv::Scalar(255, 0, 0),     // Bleu pour champignon
        cv::Scalar(0, 0, 255),     // Rouge pour chorizo
        cv::Scalar(0, 255, 255),   // Jaune pour fromage
        cv::Scalar(255, 0, 255),   // Magenta pour jambon
        cv::Scalar(0, 255, 0),     // Vert pour poivron
        cv::Scalar(0, 128, 255)    // Orange pour tomate
    };

    while (!interrupted)
    {
        cap >> bgr;
        frame = *frame_ptr;
        cvtdl_object_t obj_meta = {0};
        
        // Inférence du modèle
        CVI_TDL_YOLOV8_Detection(tdl_handle, &frame, &obj_meta);

        // Map pour stocker le nombre de détections par ID de classe
        std::map<int, int> class_counts;

        for (uint32_t i = 0; i < obj_meta.size; i++)
        {
            int cls = obj_meta.info[i].classes;
            
            if (cls >= 0 && cls < static_cast<int>(class_names.size())) 
            {
                // 1. Incrémente le nombre d'éléments pour cette classe
                class_counts[cls]++;

                // 2. Extraire les coordonnées
                int x1 = static_cast<int>(obj_meta.info[i].bbox.x1);
                int y1 = static_cast<int>(obj_meta.info[i].bbox.y1);
                int x2 = static_cast<int>(obj_meta.info[i].bbox.x2);
                int y2 = static_cast<int>(obj_meta.info[i].bbox.y2);

                // Calcul du centre de l'ingrédient
                int center_x = (x1 + x2) / 2;
                int center_y = (y1 + y2) / 2;

                cv::Rect r(x1, y1, x2 - x1, y2 - y1);
                cv::Scalar color = class_colors[cls];

                // Tracer le rectangle autour de l'objet
                cv::rectangle(bgr, r, color, 2, 8, 0);

                // Dessiner un petit cercle au centre de l'objet
                cv::circle(bgr, cv::Point(center_x, center_y), 4, color, -1);

                // Libellé avec Nom + Coordonnées (X, Y) du centre
                std::string label_pos = class_names[cls] + " (" + std::to_string(center_x) + "," + std::to_string(center_y) + ")";
                
                cv::putText(bgr,
                            label_pos,
                            cv::Point(x1, std::max(y1 - 6, 15)),
                            cv::FONT_HERSHEY_DUPLEX,
                            0.5,
                            color,
                            1);
            }
        }

        // --- Panneau Récapitulatif : Nombre d'éléments par classe (Haut-Gauche) ---
        int overlay_y = 25;
        for (size_t c = 0; c < class_names.size(); c++)
        {
            if (class_counts[c] > 0)
            {
                std::string summary = class_names[c] + ": " + std::to_string(class_counts[c]);
                
                // Contour noir pour lisibilité
                cv::putText(bgr, summary, cv::Point(11, overlay_y + 1), cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 0, 0), 2);
                // Texte couleur
                cv::putText(bgr, summary, cv::Point(10, overlay_y), cv::FONT_HERSHEY_SIMPLEX, 0.6, class_colors[c], 2);
                
                overlay_y += 22;
            }
        }

        // Libération obligatoire des structures dynamiques TDL à chaque frame
        CVI_TDL_Free(&obj_meta);

        test.write(bgr);
        bgr.release();
    }

    printf("Stopping stream...\n");
    test.stop();
    cap.release();

    CVI_TDL_DestroyHandle(tdl_handle);

    return ret;
}
