# YoloCamera

Détection de modèles YOLO en temps réel sur des images issues d'une caméra CSI et visualisation des détections via un flux vidéo MJPEG.

## Environnement et Compilation

Pour configurer l'environnement de développement, vous devez utiliser le nouveau CVI SDK, disponible en téléchargement ici :
🔗 [Nouveau CVI SDK (.zip)](https://drive.google.com/file/d/1qmjhkoYXKGXEXX93h1M48VMmCPpuJArx/view?usp=sharing)

Extrayez l'archive, puis chargez les variables d'environnement. Il est impératif de lancer le script `source.sh` pour gérer correctement les chemins vers le SDK et le compilateur (il se charge notamment de renseigner la variable d'environnement `CVI_SDK`) :

```bash
source source.sh
