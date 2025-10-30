#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

char board[8][8];

// Variáveis de estado global (Flags de roque)
int white_king_moved = 0, black_king_moved = 0;
int white_rook_a_moved = 0, white_rook_h_moved = 0;
int black_rook_a_moved = 0, black_rook_h_moved = 0;

// --- Funções Auxiliares Básicas ---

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
    printf("  a b c d e f g h\n\n");
}

int in_bounds(int r,int c){ return r>=0 && r<8 && c>=0 && c<8; }
int is_white(char p){ return p>='A' && p<='Z'; }
int is_black(char p){ return p>='a' && p<='z'; }
int same_side(char p1,char p2){
    if (p1=='.' || p2=='.') return 0;
    return (is_white(p1) && is_white(p2)) || (is_black(p1) && is_black(p2));
}

void copy_board(char dst[8][8], char src[8][8]){
    for (int i=0;i<8;i++) for (int j=0;j<8;j++) dst[i][j]=src[i][j];
}

void find_king(char b[8][8], int white, int *kr,int *kc){
    char target = white ? 'K' : 'k';
    for (int r=0;r<8;r++) for (int c=0;c<8;c++) if (b[r][c]==target){ *kr=r; *kc=c; return; }
    *kr=-1; *kc=-1;
}

int coord_to_index(const char *s, int *r, int *c){
    if (strlen(s)!=2) return 0;
    char file = s[0], rank = s[1];
    if (file<'a' || file>'h' || rank<'1' || rank>'8') return 0;
    *c = file - 'a';
    *r = 8 - (rank - '0');
    return 1;
}

// --- Funções de Movimento (Base para Validação) ---

int validate_straight_clear(char b[8][8], int sr,int sc,int tr,int tc){
    if (sr==tr){
        int step = (tc>sc)?1:-1;
        for (int c=sc+step;c!=tc;c+=step) if (b[sr][c]!='.') return 0;
        return 1;
    }
    if (sc==tc){
        int step = (tr>sr)?1:-1;
        for (int r=sr+step;r!=tr;r+=step) if (b[r][sc]!='.') return 0;
        return 1;
    }
    return 0;
}

int validate_diag_clear(char b[8][8], int sr,int sc,int tr,int tc){
    if (abs(tr-sr) != abs(tc-sc)) return 0;
    int step_r = (tr>sr)?1:-1;
    int step_c = (tc>sc)?1:-1;
    int r=sr+step_r, c=sc+step_c;
    while (r!=tr && c!=tc){
        if (b[r][c] != '.') return 0;
        r+=step_r; c+=step_c;
    }
    return 1;
}

int pawn_moves_possible(char b[8][8], int sr,int sc,int tr,int tc, char p, int enp_col, int enp_row){
    int dir = is_white(p) ? -1 : 1;
    int start_row = is_white(p) ? 6 : 1;
    if (sc == tc) {
        if (tr == sr + dir && b[tr][tc]=='.') return 1;
        if (sr == start_row && tr == sr + 2*dir && b[sr+dir][sc]=='.' && b[tr][tc]=='.') return 1;
        return 0;
    } else if (abs(tc-sc)==1 && tr == sr+dir) {
        if (b[tr][tc]!='.' && !same_side(p, b[tr][tc])) return 1; // Captura normal
        // Captura En Passant: destino vazio, coluna é a enp_col e fileira correta
        if (b[tr][tc]=='.' && enp_col==tc && tr == (is_white(p) ? 2 : 5) && enp_row== (is_white(p) ? 3 : 4) ) return 1; 
        return 0;
    }
    return 0;
}

int knight_moves(int sr,int sc,int tr,int tc){
    int dr = abs(tr-sr), dc = abs(tc-sc);
    return (dr==2 && dc==1) || (dr==1 && dc==2);
}

// --- Funções de Xeque ---

// Verifica se a casa (kr, kc) está atacada pela cor 'by_white'
int is_attacked(char b[8][8], int kr,int kc, int by_white){
    for (int r=0;r<8;r++) for (int c=0;c<8;c++){
        char p = b[r][c];
        if (p=='.') continue;
        if (by_white && !is_white(p)) continue;
        if (!by_white && !is_black(p)) continue;
        
        char lower = tolower(p);
        
        if (lower=='p'){
            int dir = is_white(p)?-1:1;
            int tr = r+dir;
            if (tr==kr && (c-1==kc || c+1==kc)) return 1;
        } else if (lower=='n'){
            if (knight_moves(r,c,kr,kc)) return 1;
        } else if (lower=='b'){
            if (validate_diag_clear(b,r,c,kr,kc)) return 1;
        } else if (lower=='r'){
            if (validate_straight_clear(b,r,c,kr,kc)) return 1;
        } else if (lower=='q'){
            if (validate_straight_clear(b,r,c,kr,kc) || validate_diag_clear(b,r,c,kr,kc)) return 1;
        } else if (lower=='k'){
            if (abs(r-kr)<=1 && abs(c-kc)<=1) return 1;
        }
    }
    return 0;
}

int king_in_check(char b[8][8], int white){
    int kr,kc;
    find_king(b, white, &kr, &kc);
    if (kr==-1) return 1; 
    return is_attacked(b, kr, kc, !white); // Atacado pelo lado oposto?
}

// --- Funções de Validação Principal e Execução ---

// Checa se o movimento é pseudo-legal (válido para a peça) e roque seguro (NÃO checa se o Rei fica em xeque).
int validate_move_general(char b[8][8], int sr,int sc,int tr,int tc, int turn_white, int enp_col_local, int enp_row_local,
                          int wk_moved, int bk_moved, int wr_a, int wr_h, int br_a, int br_h){
    if (!in_bounds(sr,sc) || !in_bounds(tr,tc)) return 0;
    char p = b[sr][sc];
    if (p=='.') return 0;
    if (turn_white && !is_white(p)) return 0;
    if (!turn_white && !is_black(p)) return 0;
    if (same_side(p, b[tr][tc])) return 0;
    char lower = tolower(p);
    
    int valid = 0;

    if (lower=='p') valid = pawn_moves_possible(b,sr,sc,tr,tc,p,enp_col_local,enp_row_local);
    else if (lower=='n') valid = knight_moves(sr,sc,tr,tc);
    else if (lower=='b') valid = validate_diag_clear(b,sr,sc,tr,tc);
    else if (lower=='r') valid = validate_straight_clear(b,sr,sc,tr,tc);
    else if (lower=='q') valid = (validate_straight_clear(b,sr,sc,tr,tc) || validate_diag_clear(b,sr,sc,tr,tc));
    else if (lower=='k'){
        if (abs(sr-tr)<=1 && abs(sc-tc)<=1) valid = 1; // Movimento simples de Rei

        // Validação de Roque (Regras FIDE completas)
        if (abs(tc-sc)==2 && sr==tr){
            int is_w = is_white(p);
            int row = is_w ? 7 : 0;
            // 1. Rei não pode estar em xeque para rocar
            if (sr == row && !*(is_w ? &wk_moved : &bk_moved) && !king_in_check(b, turn_white)){
                if (tc==6 && !*(is_w ? &wr_h : &br_h) && b[row][5]=='.' && b[row][6]=='.'){ // Kingside
                    // 2. Casas f e g não podem estar atacadas
                    if (!is_attacked(b, row, 5, !turn_white) && !is_attacked(b, row, 6, !turn_white)){
                        valid = 1;
                    }
                } else if (tc==2 && !*(is_w ? &wr_a : &br_a) && b[row][3]=='.' && b[row][2]=='.' && b[row][1]=='.'){ // Queenside
                    // 2. Casas d e c não podem estar atacadas
                    if (!is_attacked(b, row, 3, !turn_white) && !is_attacked(b, row, 2, !turn_white)){
                        valid = 1;
                    }
                }
            }
        }
    }
    return valid;
}

// Executa o movimento e atualiza os flags de estado.
void make_move_general(char b[8][8], int sr,int sc,int tr,int tc, int *wk_moved, int *bk_moved, int *wr_a, int *wr_h, int *br_a, int *br_h, int *enp_col_out, int *enp_row_out){
    char p = b[sr][sc];
    // Por padrão, limpa o estado de En Passant para o próximo turno
    *enp_col_out = -1; 
    *enp_row_out = -1;

    // Checa por Captura En Passant
    if (tolower(p)=='p' && sc!=tc && b[tr][tc]=='.') {
        // En passant move. Remove o peão capturado (que está uma casa atrás do destino).
        int cap_r = is_white(p) ? tr+1 : tr-1;
        b[cap_r][tc] = '.';
    }
    
    // Roque
    if (tolower(p)=='k' && abs(tc-sc)==2){
        if (p=='K'){ // white
            if (tc==6){ b[7][6]='K'; b[7][5]='R'; b[7][4]='.'; b[7][7]='.'; *wk_moved=1; *wr_h=1; return;}
            if (tc==2){ b[7][2]='K'; b[7][3]='R'; b[7][4]='.'; b[7][0]='.'; *wk_moved=1; *wr_a=1; return;}
        } else { // black
            if (tc==6){ b[0][6]='k'; b[0][5]='r'; b[0][4]='.'; b[0][7]='.'; *bk_moved=1; *br_h=1; return;}
            if (tc==2){ b[0][2]='k'; b[0][3]='r'; b[0][4]='.'; b[0][0]='.'; *bk_moved=1; *br_a=1; return;}
        }
    }
    
    // Movimento Normal
    b[tr][tc] = b[sr][sc];
    b[sr][sc] = '.';
    
    // Marca flags de movimento
    if (p=='K') *wk_moved=1;
    if (p=='k') *bk_moved=1;
    if (p=='R' && sr==7 && sc==0) *wr_a=1;
    if (p=='R' && sr==7 && sc==7) *wr_h=1;
    if (p=='r' && sr==0 && sc==0) *br_a=1;
    if (p=='r' && sr==0 && sc==7) *br_h=1;
    
    // Promoção (Rainha)
    if (p=='P' && tr==0) b[tr][tc] = 'Q';
    if (p=='p' && tr==7) b[tr][tc] = 'q';
    
    // Seta flag de En Passant se o peão moveu duas casas (coluna e fileira de destino)
    if (tolower(p)=='p' && abs(tr-sr)==2) { 
        *enp_col_out = tc; 
        *enp_row_out = tr;
    }
}

// Verifica se existe QUALQUER movimento legal para a cor atual.
int any_legal_move_exists(char b[8][8], int turn_white, int wk_moved, int bk_moved, int wr_a, int wr_h, int br_a, int br_h, int enp_col_loc, int enp_row_loc){
    for (int sr=0;sr<8;sr++) for (int sc=0;sc<8;sc++){
        char p = b[sr][sc];
        if (p=='.') continue;
        if (turn_white && !is_white(p)) continue;
        if (!turn_white && !is_black(p)) continue;
        for (int tr=0;tr<8;tr++) for (int tc=0;tc<8;tc++){
            // 1. Checa se é pseudo-legal (válido para a peça)
            if (!validate_move_general(b,sr,sc,tr,tc,turn_white,enp_col_loc,enp_row_loc,wk_moved,bk_moved,wr_a,wr_h,br_a,br_h)) continue;
            
            // 2. Checa se o movimento deixa o Rei seguro (o mais importante)
            char copy[8][8]; copy_board(copy,b);
            int wk2=wk_moved, bk2=bk_moved, wra2=wr_a, wrh2=wr_h, bra2=br_a, brh2=br_h;
            int enp_c_out=-1,enp_r_out=-1;
            
            make_move_general(copy,sr,sc,tr,tc,&wk2,&bk2,&wra2,&wrh2,&bra2,&brh2,&enp_c_out,&enp_r_out);
            
            if (!king_in_check(copy, turn_white)) {
                return 1; // Movimento legal encontrado!
            }
        }
    }
    return 0;
}

int main(){
    init_board();
    int turn_white = 1;
    char from[8], to[8];
    
    // Flags de estado
    int wk_moved = 0, bk_moved = 0;
    int wr_a = 0, wr_h = 0, br_a = 0, br_h = 0;
    // En Passant: Coluna e Fileira de destino do peão que moveu 2 casas (ex: e4, e5)
    int enp_col_local = -1, enp_row_local = -1; 

    printf("Chess - Nível Mestre (Regras FIDE Completas)\n");
    while (1){
        print_board();
        
        // --- Checagem de Fim de Jogo ---
        int is_check = king_in_check(board, turn_white);
        int has_legal_move = any_legal_move_exists(board, turn_white, wk_moved, bk_moved, wr_a, wr_h, br_a, br_h, enp_col_local, enp_row_local);
        
        if (is_check && !has_legal_move) {
            printf("---------------------------\n");
            printf("XEQUE-MATE! %s perde.\n", turn_white ? "White" : "Black");
            printf("---------------------------\n");
            break;
        } else if (!is_check && !has_legal_move) {
            printf("---------------------------\n");
            printf("AFOGAMENTO (STALEMATE)! O jogo é empate.\n");
            printf("---------------------------\n");
            break;
        } else if (is_check) {
            printf("%s está em XEQUE!\n", turn_white ? "White" : "Black");
        }
        
        printf("%s move (ex: e2 e4) or 'exit': ", turn_white ? "White" : "Black");
        if (scanf("%s", from)!=1) break;
        if (strcmp(from,"exit")==0) break;
        if (scanf("%s", to)!=1) break;
        
        int sr,sc,tr,tc;
        if (!coord_to_index(from,&sr,&sc) || !coord_to_index(to,&tr,&tc)) {
            printf("Formato invalido. Use exemplo: e2 e4\n");
            while(getchar()!='\n');
            continue;
        }
        
        // 1. Valida se o movimento é pseudo-legal
        if (!validate_move_general(board,sr,sc,tr,tc,turn_white,enp_col_local,enp_row_local,wk_moved,bk_moved,wr_a,wr_h,br_a,br_h)) {
            printf("Movimento inválido para a peça ou regras (roque/en-passant).\n");
            continue;
        }
        
        // 2. Valida se o movimento não deixa o Rei em xeque (testa na cópia)
        char copy[8][8]; copy_board(copy, board);
        int wk2=wk_moved, bk2=bk_moved, wra2=wr_a, wrh2=wr_h, bra2=br_a, brh2=br_h;
        int enp_c_next, enp_r_next;
        
        make_move_general(copy,sr,sc,tr,tc,&wk2,&bk2,&wra2,&wrh2,&bra2,&brh2,&enp_c_next,&enp_r_next);
        
        if (king_in_check(copy, turn_white)){
            printf("Movimento ilegal: seu rei ficaria em xeque.\n");
            continue;
        }

        // 3. Se for seguro, executa no tabuleiro real e atualiza flags
        make_move_general(board,sr,sc,tr,tc,&wk_moved,&bk_moved,&wr_a,&wr_h,&br_a,&br_h,&enp_col_local,&enp_row_local);
        
        turn_white = !turn_white;
    }
    return 0;
}