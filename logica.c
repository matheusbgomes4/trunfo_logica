#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h> 

char board[8][8];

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
    printf("  a b c d e f g h\n");
    for (int r=0;r<8;r++){
        printf("%d ", 8-r);
        for (int c=0;c<8;c++){
            printf("%c ", board[r][c]);
        }
        printf("%d\n", 8-r);
    }
    printf("  a b c d e f g h\n");
}

int in_bounds(int r,int c){ return r>=0 && r<8 && c>=0 && c<8; }

int is_white(char p){ return p>='A' && p<='Z'; }
int is_black(char p){ return p>='a' && p<='z'; }

int same_side(char p1,char p2){
    if (p1=='.' || p2=='.') return 0;
    return (is_white(p1) && is_white(p2)) || (is_black(p1) && is_black(p2));
}

int validate_pawn(int sr,int sc,int tr,int tc,char p){
    int dir = is_white(p) ? -1 : 1; // peão branco move para cima (-1), peão preto move para baixo (+1)
    int start_row = is_white(p) ? 6 : 1;
    // movimento para frente
    if (sc == tc) {
        if (tr == sr + dir && board[tr][tc]=='.') return 1;
        if (sr == start_row && tr == sr + 2*dir && board[sr+dir][sc]=='.' && board[tr][tc]=='.') return 1;
        return 0;
    } else if (abs(tc-sc)==1 && tr == sr+dir) {
        // captura diagonal se houver peça adversária
        if (board[tr][tc]!='.' && !same_side(p, board[tr][tc])) return 1;
        return 0;
    }
    return 0;
}

int validate_knight(int sr,int sc,int tr,int tc){
    int dr = abs(tr-sr), dc = abs(tc-sc);
    return (dr==2 && dc==1) || (dr==1 && dc==2);
}

int validate_straight(int sr,int sc,int tr,int tc){
    if (sr==tr){
        int step = (tc>sc)?1:-1;
        for (int c=sc+step;c!=tc;c+=step) if (board[sr][c]!='.') return 0;
        return 1;
    }
    if (sc==tc){
        int step = (tr>sr)?1:-1;
        for (int r=sr+step;r!=tr;r+=step) if (board[r][sc]!='.') return 0;
        return 1;
    }
    return 0;
}

int validate_diag(int sr,int sc,int tr,int tc){
    if (abs(tr-sr) != abs(tc-sc)) return 0;
    int step_r = (tr>sr)?1:-1;
    int step_c = (tc>sc)?1:-1;
    int r=sr+step_r, c=sc+step_c;
    while (r!=tr && c!=tc){
        if (board[r][c] != '.') return 0;
        r+=step_r; c+=step_c;
    }
    return 1;
}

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
        return (abs(sr-tr)<=1 && abs(sc-tc)<=1);
    }
    return 0;
}

void make_move(int sr,int sc,int tr,int tc){
    board[tr][tc] = board[sr][sc];
    board[sr][sc] = '.';
}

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
    printf("Xadrez - Nível Iniciante (movimentos basicos)\n");
    while (1){
        print_board();
        printf("Movimento do %s (ex: e2 e4) ou 'exit': ", turn_white ? "Branco" : "Preto");
        if (scanf("%s", from)!=1) break;
        if (strcmp(from,"exit")==0) break;
        if (scanf("%s", to)!=1) break;
        int sr,sc,tr,tc;
        if (!coord_to_index(from,&sr,&sc) || !coord_to_index(to,&tr,&tc)) {
            printf("Formato invalido. Use exemplo: e2 e4\n");
            // Limpa o buffer de entrada
            while(getchar()!='\n'); 
            continue;
        }
        if (validate_move(sr,sc,tr,tc,turn_white)){
            make_move(sr,sc,tr,tc);
            turn_white = !turn_white;
        } else {
            printf("Movimento invalido para a peca ou destino ocupado/fora de regra.\n");
        }
    }
    return 0;
}