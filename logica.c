/* chess_aventureiro.c
    Nível Aventureiro - adiciona captura, roque simples, promocao de peao
    Compile: gcc -std=c99 -o chess_aventureiro chess_aventureiro.c
*/

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h> // Necessário para abs()

char board[8][8];
int white_king_moved = 0, black_king_moved = 0;
int white_rook_a_moved = 0, white_rook_h_moved = 0;
int black_rook_a_moved = 0, black_rook_h_moved = 0;

void init_board() {
    const char *rows[8] = {
        "rnbqkbnr",
        "pppppppp",
        "........",
        "........",
        "........",
        "........",
        "PPPPPPPP",
        "RNBQKBNR"
    };
    for (int i=0;i<8;i++) for (int j=0;j<8;j++) board[i][j]=rows[i][j];
}

void print_board() {
    printf("\n  a b c d e f g h\n");
    for (int r=0;r<8;r++){
        printf("%d ", 8-r);
        for (int c=0;c<8;c++){
            printf("%c ", board[r][c]);
        }
        printf("%d\n", 8-r);
    }
    printf("  a b c d e f g h\n\n"); // Adicionadas novas linhas para melhor espaçamento
}

// Verifica se a posição está dentro dos limites do tabuleiro
int in_bounds(int r,int c){ return r>=0 && r<8 && c>=0 && c<8; }
// Verifica se a peça é branca (maiúscula)
int is_white(char p){ return p>='A' && p<='Z'; }
// Verifica se a peça é preta (minúscula)
int is_black(char p){ return p>='a' && p<='z'; }

// Verifica se duas peças são do mesmo lado
int same_side(char p1,char p2){
    if (p1=='.' || p2=='.') return 0;
    return (is_white(p1) && is_white(p2)) || (is_black(p1) && is_black(p2));
}

// Valida movimentos do Peão
int validate_pawn(int sr,int sc,int tr,int tc,char p){
    int dir = is_white(p) ? -1 : 1; // -1 para branco (cima), 1 para preto (baixo)
    int start_row = is_white(p) ? 6 : 1;

    // 1. Movimento em linha reta (sem captura)
    if (sc == tc) {
        // Um passo
        if (tr == sr + dir && board[tr][tc]=='.') return 1;
        // Dois passos (apenas na primeira jogada)
        if (sr == start_row && tr == sr + 2*dir && board[sr+dir][sc]=='.' && board[tr][tc]=='.') return 1;
    }
    
    // 2. Captura diagonal
    if (abs(tc-sc)==1 && tr == sr+dir) {
        // Se a casa de destino não está vazia e é uma peça adversária
        if (board[tr][tc]!='.' && !same_side(p, board[tr][tc])) return 1;
    }
    
    return 0; // Movimento inválido ou regra não cumprida
}

// Valida movimentos do Cavalo (L)
int validate_knight(int sr,int sc,int tr,int tc){
    int dr = abs(tr-sr), dc = abs(tc-sc);
    return (dr==2 && dc==1) || (dr==1 && dc==2);
}

// Valida movimentos em linha reta (Torre e Rainha)
int validate_straight(int sr,int sc,int tr,int tc){
    if (sr==tr){ // Movimento horizontal
        int step = (tc>sc)?1:-1;
        for (int c=sc+step;c!=tc;c+=step) if (board[sr][c]!='.') return 0;
        return 1;
    }
    if (sc==tc){ // Movimento vertical
        int step = (tr>sr)?1:-1;
        for (int r=sr+step;r!=tr;r+=step) if (board[r][sc]!='.') return 0;
        return 1;
    }
    return 0; // Não é um movimento em linha reta
}

// Valida movimentos na diagonal (Bispo e Rainha)
int validate_diag(int sr,int sc,int tr,int tc){
    if (abs(tr-sr) != abs(tc-sc)) return 0; // Não é diagonal
    int step_r = (tr>sr)?1:-1;
    int step_c = (tc>sc)?1:-1;
    int r=sr+step_r, c=sc+step_c;
    while (r!=tr && c!=tc){
        if (board[r][c] != '.') return 0; // Peça bloqueando o caminho
        r+=step_r; c+=step_c;
    }
    return 1;
}

// Validação principal (pseudo-legal)
int validate_move(int sr,int sc,int tr,int tc, int turn_white){
    if (!in_bounds(sr,sc) || !in_bounds(tr,tc)) return 0;
    char p = board[sr][sc];
    if (p=='.') return 0;
    if (turn_white && !is_white(p)) return 0;
    if (!turn_white && !is_black(p)) return 0;
    if (same_side(p, board[tr][tc])) return 0;

    char lower = tolower(p);
    if (lower=='p') return validate_pawn(sr,sc,tr,tc,p);
    if (lower=='n') return validate_knight(sr,sc,tr,tc);
    if (lower=='b') return validate_diag(sr,sc,tr,tc);
    if (lower=='r') return validate_straight(sr,sc,tr,tc);
    if (lower=='q') return (validate_straight(sr,sc,tr,tc) || validate_diag(sr,sc,tr,tc));
    if (lower=='k') {
        if (abs(sr-tr)<=1 && abs(sc-tc)<=1) return 1;
        // Roque básico (rei move duas casas em direção à torre)
        if (is_white(p) && sr==7 && sc==4 && tr==7 && (tc==6 || tc==2)) {
            // Kingside (curto)
            if (tc==6 && !white_king_moved && !white_rook_h_moved && board[7][5]=='.' && board[7][6]=='.') return 1;
            // Queenside (longo)
            if (tc==2 && !white_king_moved && !white_rook_a_moved && board[7][3]=='.' && board[7][2]=='.' && board[7][1]=='.') return 1;
        }
        if (!is_white(p) && sr==0 && sc==4 && tr==0 && (tc==6 || tc==2)) {
            // Kingside (curto)
            if (tc==6 && !black_king_moved && !black_rook_h_moved && board[0][5]=='.' && board[0][6]=='.') return 1;
            // Queenside (longo)
            if (tc==2 && !black_king_moved && !black_rook_a_moved && board[0][3]=='.' && board[0][2]=='.' && board[0][1]=='.') return 1;
        }
        return 0;
    }
    return 0;
}

// Executa o Roque
void perform_castle(int sr,int sc,int tr,int tc){
    // assume validated
    if (sr==7 && sc==4 && tr==7 && tc==6) { // white kingside
        board[7][6] = 'K'; board[7][5] = 'R';
        board[7][4]='.'; board[7][7]='.';
        white_king_moved = white_rook_h_moved = 1;
    } else if (sr==7 && sc==4 && tr==7 && tc==2) { // white queenside
        board[7][2] = 'K'; board[7][3] = 'R';
        board[7][4]='.'; board[7][0]='.';
        white_king_moved = white_rook_a_moved = 1;
    } else if (sr==0 && sc==4 && tr==0 && tc==6) { // black kingside
        board[0][6] = 'k'; board[0][5] = 'r';
        board[0][4]='.'; board[0][7]='.';
        black_king_moved = black_rook_h_moved = 1;
    } else if (sr==0 && sc==4 && tr==0 && tc==2) { // black queenside
        board[0][2] = 'k'; board[0][3] = 'r';
        board[0][4]='.'; board[0][0]='.';
        black_king_moved = black_rook_a_moved = 1;
    }
}

// Executa o Movimento
void make_move(int sr,int sc,int tr,int tc){
    char p = board[sr][sc];
    // Detecção e execução do roque
    if (tolower(p)=='k' && abs(tc-sc)==2) {
        perform_castle(sr,sc,tr,tc);
        return;
    }
    board[tr][tc] = board[sr][sc];
    board[sr][sc] = '.';
    // Atualiza flags de movimento para roque
    if (p=='K') white_king_moved = 1;
    if (p=='k') black_king_moved = 1;
    if (p=='R' && sr==7 && sc==0) white_rook_a_moved = 1;
    if (p=='R' && sr==7 && sc==7) white_rook_h_moved = 1;
    if (p=='r' && sr==0 && sc==0) black_rook_a_moved = 1;
    if (p=='r' && sr==0 && sc==7) black_rook_h_moved = 1;
    // Promoção automática para Rainha
    if (board[0][tc]=='P') { board[0][tc]='Q'; }
    if (board[7][tc]=='p') { board[7][tc]='q'; }
}

// Converte notação de xadrez (ex: e2) para índices de array (r, c)
int coord_to_index(const char *s, int *r, int *c){
    if (strlen(s)!=2) return 0;
    char file = s[0], rank = s[1];
    if (file<'a' || file>'h' || rank<'1' || rank>'8') return 0;
    *c = file - 'a';
    *r = 8 - (rank - '0');
    return 1;
}

int main(){
    init_board();
    int turn_white = 1;
    char from[8], to[8];
    printf("Chess - Nível Aventureiro (captura, roque simples, promocao)\n");
    while (1){
        print_board();
        printf("%s move (ex: e2 e4) or 'exit': ", turn_white ? "White" : "Black");
        if (scanf("%s", from)!=1) break;
        if (strcmp(from,"exit")==0) break;
        if (scanf("%s", to)!=1) break;
        int sr,sc,tr,tc;
        if (!coord_to_index(from,&sr,&sc) || !coord_to_index(to,&tr,&tc)) {
            printf("Formato invalido. Use exemplo: e2 e4\n");
            while(getchar()!='\n'); // Limpa buffer
            continue;
        }
        if (validate_move(sr,sc,tr,tc,turn_white)){
            make_move(sr,sc,tr,tc);
            turn_white = !turn_white;
        } else {
            printf("Movimento invalido para a peca ou regras do roque/promocao.\n");
        }
    }
    return 0;
}