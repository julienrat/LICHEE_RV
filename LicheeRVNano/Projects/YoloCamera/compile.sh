#!/bin/bash

# Arrêter le script immédiatement si une commande échoue
set -e

# ==========================================
# Définition des couleurs pour l'affichage
# ==========================================
C_RESET='\e[0m'
C_STEP='\e[1;36m'    # Cyan en gras (pour les grandes étapes)
C_INFO='\e[1;34m'    # Bleu en gras (pour les infos)
C_SUCCESS='\e[1;32m' # Vert en gras (pour les réussites)
C_WARNING='\e[1;33m' # Jaune en gras (pour les variables clés)
C_ERROR='\e[1;31m'   # Rouge en gras (pour les erreurs)

# ==========================================
# Fonctions d'affichage personnalisées
# ==========================================
function step() { echo -e "\n${C_STEP}=====> $1 <=====${C_RESET}"; }
function info() { echo -e "${C_INFO}[INFO]${C_RESET} $1"; }
function success() { echo -e "${C_SUCCESS}[SUCCÈS]${C_RESET} $1"; }
function error() { echo -e "${C_ERROR}[ERREUR]${C_RESET} $1"; exit 1; }

# ==========================================
# Début du script
# ==========================================

step "Initialisation de l'environnement"
export COMPILER="/home/saloon/developpement/licheerv/host-tools/gcc/riscv64-linux-musl-x86_64/bin"
export SDK_PATH="/home/saloon/developpement/licheerv/"
info "COMPILER configuré : ${C_WARNING}$COMPILER${C_RESET}"
info "SDK_PATH configuré : ${C_WARNING}$SDK_PATH${C_RESET}"

step "Préparation du répertoire de compilation"
if [ -d "build" ]; then
    info "Suppression de l'ancien dossier build..."
    rm -rf build
fi
info "Création du dossier build..."
mkdir -p build
cd build || error "Impossible d'accéder au répertoire build."

step "Génération des fichiers CMake"
info "Lancement de CMake..."
cmake ..

step "Compilation du projet"
# Détection du nombre de cœurs disponibles
CORES=$(nproc)
info "Nombre de cœurs CPU détectés : ${C_WARNING}${CORES}${C_RESET}"
info "Lancement de la compilation parallèle (make -j${CORES})..."
make -j"$CORES"

step "Déploiement vers la cible"
TARGET_NAME="stream_yolov8"
EXE_FILE="bin/$TARGET_NAME"
REMOTE_USER="root"
REMOTE_HOST="192.168.1.24"
REMOTE_PATH="/root"

if [ -f "$EXE_FILE" ]; then
    success "Exécutable trouvé : $EXE_FILE"
    
    info "Connexion SSH à $REMOTE_HOST pour nettoyage..."
    ssh "${REMOTE_USER}@${REMOTE_HOST}" "rm -f ${REMOTE_PATH}/${TARGET_NAME}"
    success "Ancien exécutable supprimé (s'il existait)."

    info "Transfert SCP du nouveau binaire..."
    scp "$EXE_FILE" "${REMOTE_USER}@${REMOTE_HOST}:${REMOTE_PATH}/"
    
    echo ""
    success "🎉 Déploiement terminé avec succès vers ${C_WARNING}${REMOTE_HOST}:${REMOTE_PATH}/${TARGET_NAME}${C_RESET} !"
else
    error "L'exécutable $EXE_FILE n'a pas été trouvé. La compilation a peut-être échoué silencieusement."
fi
