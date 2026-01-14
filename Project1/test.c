#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define MAX_NAME_LEN 20
#define TOTAL_CHARACTERS 6
#define SELECTABLE_CHARS 3
#define MAX_HISTORY 100

// 结构体定义
typedef struct {
    char name[MAX_NAME_LEN];
    int originalIndex;  // 原始录入索引（1-6）
    int position;       // 当前牌序（1-6）
    int isInitial;      // 是否是初始三张牌
    int isPlayable;     // 是否可出（牌序1-3）
} Character;

// 全局变量
Character characters[TOTAL_CHARACTERS];
int turnHistory[MAX_HISTORY];           // 出牌历史记录（记录角色原始索引）
int turnCount = 0;                      // 当前回合数
char filename[100] = "排轴记录.txt";    // 输出文件名

// 函数声明
void initializeCharacters();
void printCharacters();
void selectInitialCards();
void initializePositions();
void printCurrentPlayable();
void playCard(int choice);
void adjustPositions(int playedPos);
void saveToFile();
void clearInputBuffer();
int findCharacterByPosition(int pos);

int main() {
    printf("========== 游戏排轴辅助工具 ==========\n\n");

    // 初始化随机数种子
    srand(time(NULL));

    // 1. 录入角色名字
    initializeCharacters();

    // 2. 显示所有角色并选择初始三张牌
    printf("\n所有角色：\n");
    printCharacters();

    printf("\n========== 选择初始三张牌 ==========\n");
    selectInitialCards();

    // 3. 初始化牌序
    initializePositions();

    printf("\n牌序初始化完成！\n");

    // 4. 开始排轴阶段
    printf("\n========== 开始排轴 ==========\n");
    printf("当前牌序（1-6号）：\n");
    for (int pos = 1; pos <= TOTAL_CHARACTERS; pos++) {
        int idx = findCharacterByPosition(pos);
        printf("%d号牌: %s\n", pos, characters[idx].name);
    }

    printf("\n可出牌位（1-3号）：\n");
    printCurrentPlayable();

    printf("\n输入对应数字选择要出的牌（1-3），输入-1结束排轴\n");
    printf("规则说明：\n");
    printf("1. 只能出牌序为1、2、3的牌\n");
    printf("2. 出牌后，该牌沉底变为6号牌\n");
    printf("3. 牌序大于出牌的牌，顺序前移一位\n");

    int choice;

    while (1) {
        printf("\n=== 第 %d 回合 ===\n", turnCount + 1);
        printf("当前可出牌：\n");
        printCurrentPlayable();

        printf("\n请选择要出的牌（输入数字1-3）：");
        scanf("%d", &choice);
        clearInputBuffer();

        // 检查是否结束
        if (choice == -1) {
            printf("排轴结束，共进行了 %d 回合\n", turnCount);
            break;
        }

        // 检查输入有效性
        if (choice < 1 || choice > SELECTABLE_CHARS) {
            printf("输入无效！请输入1-3之间的数字，或输入-1结束\n");
            continue;
        }

        // 执行出牌
        playCard(choice);

        // 显示当前所有牌序
        printf("\n当前牌序状态：\n");
        for (int pos = 1; pos <= TOTAL_CHARACTERS; pos++) {
            int idx = findCharacterByPosition(pos);
            printf("%d号牌: %s", pos, characters[idx].name);

            // 标记刚出过的牌
            if (turnCount > 0) {
                int lastPlayedIdx = -1;
                for (int i = 0; i < TOTAL_CHARACTERS; i++) {
                    if (characters[i].originalIndex == turnHistory[turnCount - 1]) {
                        lastPlayedIdx = i;
                        break;
                    }
                }
                if (idx == lastPlayedIdx) {
                    printf(" ← 上回合出牌");
                }
            }

            printf("\n");
        }
    }

    // 5. 保存结果到文件
    saveToFile();

    printf("\n排轴已保存到文件：%s\n", filename);
    printf("程序结束，感谢使用！\n");

    return 0;
}

// 初始化角色信息（只录入名字）
void initializeCharacters() {
    printf("请按顺序录入6位角色的名字：\n");

    for (int i = 0; i < TOTAL_CHARACTERS; i++) {
        printf("角色%d的名字: ", i + 1);

        // 读取输入
        char input[MAX_NAME_LEN];
        fgets(input, MAX_NAME_LEN, stdin);

        // 去除换行符
        size_t len = strlen(input);
        if (len > 0 && input[len - 1] == '\n') {
            input[len - 1] = '\0';
        }

        // 如果输入为空，使用默认名
        if (strlen(input) == 0) {
            sprintf(characters[i].name, "角色%d", i + 1);
        }
        else {
            strcpy(characters[i].name, input);
        }

        characters[i].originalIndex = i + 1;  // 原始录入索引
        characters[i].isInitial = 0;
    }
}

// 打印所有角色信息
void printCharacters() {
    for (int i = 0; i < TOTAL_CHARACTERS; i++) {
        printf("%d. %s\n", characters[i].originalIndex, characters[i].name);
    }
}

// 选择初始三张牌
void selectInitialCards() {
    printf("请从6位角色中选择3张初始牌（输入数字1-6，用空格分隔）：\n");

    int selected = 0;
    int selections[SELECTABLE_CHARS];

    while (selected < SELECTABLE_CHARS) {
        printf("选择第 %d 张初始牌（剩余%d张）：", selected + 1, SELECTABLE_CHARS - selected);

        char input[100];
        fgets(input, sizeof(input), stdin);

        char* token = strtok(input, " \n");
        while (token != NULL && selected < SELECTABLE_CHARS) {
            int choice = atoi(token);

            if (choice >= 1 && choice <= TOTAL_CHARACTERS) {
                // 检查是否重复选择
                int isDuplicate = 0;
                for (int i = 0; i < selected; i++) {
                    if (selections[i] == choice) {
                        isDuplicate = 1;
                        printf("角色 %s 已被选择，请重新选择\n", characters[choice - 1].name);
                        break;
                    }
                }

                if (!isDuplicate) {
                    selections[selected] = choice;
                    selected++;
                }
            }
            else {
                printf("输入无效，请输入1-6之间的数字\n");
            }

            token = strtok(NULL, " \n");
        }

        if (selected < SELECTABLE_CHARS) {
            printf("请继续选择\n");
        }
    }

    // 设置初始牌
    for (int i = 0; i < SELECTABLE_CHARS; i++) {
        int charIndex = selections[i] - 1;
        characters[charIndex].isInitial = 1;
        printf("初始牌%d: %s\n", i + 1, characters[charIndex].name);
    }
}

// 初始化牌序
void initializePositions() {
    printf("\n初始化牌序...\n");

    // 第一步：初始三张牌按照原始录入顺序成为1、2、3号牌
    int initialCount = 0;
    for (int i = 0; i < TOTAL_CHARACTERS; i++) {
        if (characters[i].isInitial) {
            initialCount++;
            characters[i].position = initialCount;  // 1, 2, 3
            characters[i].isPlayable = 1;
            printf("初始牌序%d: %s (原%d号)\n",
                initialCount,
                characters[i].name,
                characters[i].originalIndex);
        }
    }

    // 第二步：剩下的3张牌随机成为4、5、6号牌
    printf("\n剩余角色随机分配牌序4、5、6...\n");

    // 收集非初始角色
    int remaining[TOTAL_CHARACTERS - SELECTABLE_CHARS];
    int remCount = 0;

    for (int i = 0; i < TOTAL_CHARACTERS; i++) {
        if (!characters[i].isInitial) {
            remaining[remCount] = i;
            remCount++;
        }
    }

    // 随机排列剩余角色
    for (int i = remCount - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int temp = remaining[i];
        remaining[i] = remaining[j];
        remaining[j] = temp;
    }

    // 分配4、5、6号牌序
    for (int i = 0; i < remCount; i++) {
        int charIndex = remaining[i];
        characters[charIndex].position = SELECTABLE_CHARS + 1 + i;  // 4, 5, 6
        characters[charIndex].isPlayable = 0;
        printf("牌序%d: %s (原%d号)\n",
            characters[charIndex].position,
            characters[charIndex].name,
            characters[charIndex].originalIndex);
    }
}

// 打印当前可出的牌（牌序1-3）
void printCurrentPlayable() {
    for (int pos = 1; pos <= SELECTABLE_CHARS; pos++) {
        int charIndex = findCharacterByPosition(pos);
        printf("%d. %d号牌: %s\n",
            pos,
            pos,
            characters[charIndex].name);
    }
}

// 执行出牌操作
void playCard(int choice) {
    // 选择1对应1号牌，选择2对应2号牌，选择3对应3号牌
    int targetPos = choice;

    // 查找拥有这个牌序的角色
    int charIndex = findCharacterByPosition(targetPos);

    if (charIndex == -1) {
        printf("错误：找不到牌序为%d的角色！\n", targetPos);
        return;
    }

    printf("第 %d 回合出了：%s (%d号牌)\n",
        turnCount + 1,
        characters[charIndex].name,
        targetPos);

    // 记录历史（记录角色的原始索引）
    turnHistory[turnCount] = characters[charIndex].originalIndex;
    turnCount++;

    // 调整所有牌的牌序
    adjustPositions(targetPos);

    // 更新该角色为6号牌
    characters[charIndex].position = 6;
    characters[charIndex].isPlayable = 0;

    printf("%s 沉底变为6号牌\n", characters[charIndex].name);
}

// 调整牌序：出掉的牌变为6号，其他牌相应调整
void adjustPositions(int playedPos) {
    // 遍历所有角色
    for (int i = 0; i < TOTAL_CHARACTERS; i++) {
        // 如果这个角色的牌序在出牌之后（牌序大于出牌的牌序）
        if (characters[i].position > playedPos) {
            // 牌序减1
            int oldPos = characters[i].position;
            characters[i].position--;

            // 更新可出状态
            if (characters[i].position <= 3) {
                characters[i].isPlayable = 1;
            }
            else {
                characters[i].isPlayable = 0;
            }

            // 打印调整信息（只打印位置变化的）
            if (oldPos == playedPos + 1) {
                printf("%s: %d号 → %d号", characters[i].name, oldPos, characters[i].position);
                if (characters[i].position == 3) {
                    printf(" [进入可出区]");
                }
                printf("\n");
            }
        }
    }
}

// 根据牌序查找角色索引
int findCharacterByPosition(int pos) {
    for (int i = 0; i < TOTAL_CHARACTERS; i++) {
        if (characters[i].position == pos) {
            return i;
        }
    }
    return -1;
}

// 保存排轴记录到文件
void saveToFile() {
    FILE* file = fopen(filename, "w");
    if (file == NULL) {
        printf("无法创建文件！\n");
        return;
    }

    fprintf(file, "========== 游戏排轴记录 ==========\n\n");

    // 输出所有角色信息（按原始录入顺序）
    fprintf(file, "角色列表（按录入顺序）：\n");
    for (int i = 0; i < TOTAL_CHARACTERS; i++) {
        fprintf(file, "%d. %s\n", characters[i].originalIndex, characters[i].name);
    }

    fprintf(file, "\n========== 初始设置 ==========\n");

    // 输出初始三张牌
    fprintf(file, "初始三张牌：\n");
    int initCount = 0;
    for (int i = 0; i < TOTAL_CHARACTERS; i++) {
        if (characters[i].isInitial) {
            initCount++;
            fprintf(file, "初始牌序%d: %s (原%d号)\n",
                initCount,
                characters[i].name,
                characters[i].originalIndex);
        }
    }

    // 输出初始牌序
    fprintf(file, "\n初始牌序分配：\n");
    for (int pos = 1; pos <= TOTAL_CHARACTERS; pos++) {
        int idx = findCharacterByPosition(pos);
        fprintf(file, "%d号牌: %s (原%d号)\n",
            pos,
            characters[idx].name,
            characters[idx].originalIndex);
    }

    // 输出排轴顺序
    fprintf(file, "\n========== 排轴过程 ==========\n");
    fprintf(file, "共%d回合：\n\n", turnCount);

    // 模拟整个过程来显示详细逻辑
    // 创建模拟角色数组用于回溯
    Character simCharacters[TOTAL_CHARACTERS];
    for (int i = 0; i < TOTAL_CHARACTERS; i++) {
        simCharacters[i] = characters[i];
        // 重置到初始牌序
        if (simCharacters[i].isInitial) {
            // 找到初始牌序（按照isInitial的顺序）
            int initOrder = 0;
            for (int j = 0; j <= i; j++) {
                if (characters[j].isInitial) {
                    initOrder++;
                }
            }
            for (int j = 0; j < TOTAL_CHARACTERS; j++) {
                if (characters[j].originalIndex == simCharacters[i].originalIndex) {
                    simCharacters[i].position = initOrder;
                    break;
                }
            }
        }
        else {
            // 非初始角色：找到其初始随机位置
            for (int j = 0; j < TOTAL_CHARACTERS; j++) {
                if (characters[j].originalIndex == simCharacters[i].originalIndex) {
                    // 查找在剩余角色中的随机位置
                    int found = 0;
                    for (int k = 0; k < TOTAL_CHARACTERS; k++) {
                        if (!characters[k].isInitial) {
                            if (characters[k].originalIndex == simCharacters[i].originalIndex) {
                                // 这是第几个非初始角色？
                                int nonInitCount = 0;
                                for (int l = 0; l < TOTAL_CHARACTERS; l++) {
                                    if (!characters[l].isInitial) {
                                        nonInitCount++;
                                        if (l == k) {
                                            simCharacters[i].position = SELECTABLE_CHARS + nonInitCount;
                                            found = 1;
                                            break;
                                        }
                                    }
                                }
                                if (found) break;
                            }
                        }
                    }
                    if (found) break;
                }
            }
        }
    }

    // 按牌序排序显示初始状态
    fprintf(file, "初始牌序：\n");
    for (int pos = 1; pos <= TOTAL_CHARACTERS; pos++) {
        for (int i = 0; i < TOTAL_CHARACTERS; i++) {
            if (simCharacters[i].position == pos) {
                fprintf(file, "%d号: %s", pos, simCharacters[i].name);
                if (pos <= 3) fprintf(file, " [可出]");
                fprintf(file, "\n");
                break;
            }
        }
    }
    fprintf(file, "\n");

    // 模拟每一回合
    for (int turn = 0; turn < turnCount; turn++) {
        fprintf(file, "=== 第 %d 回合 ===\n", turn + 1);

        // 找出这回合出的角色（通过原始索引）
        int playedOriginalIndex = turnHistory[turn];

        // 找到这个角色在模拟数组中的索引
        int playedIndex = -1;
        int playedPos = -1;
        for (int i = 0; i < TOTAL_CHARACTERS; i++) {
            if (simCharacters[i].originalIndex == playedOriginalIndex) {
                playedIndex = i;
                playedPos = simCharacters[i].position;
                break;
            }
        }

        if (playedIndex != -1 && playedPos != -1) {
            fprintf(file, "出牌：%s (%d号牌)\n",
                simCharacters[playedIndex].name, playedPos);

            // 调整所有牌的牌序
            for (int i = 0; i < TOTAL_CHARACTERS; i++) {
                if (i != playedIndex && simCharacters[i].position > playedPos) {
                    simCharacters[i].position--;
                }
            }

            // 出牌的牌变为6号
            simCharacters[playedIndex].position = 6;

            // 显示出牌后的牌序
            fprintf(file, "出牌后牌序：\n");
            for (int pos = 1; pos <= TOTAL_CHARACTERS; pos++) {
                for (int i = 0; i < TOTAL_CHARACTERS; i++) {
                    if (simCharacters[i].position == pos) {
                        fprintf(file, "%d号: %s", pos, simCharacters[i].name);
                        if (pos <= 3) fprintf(file, " [可出]");
                        fprintf(file, "\n");
                        break;
                    }
                }
            }
            fprintf(file, "\n");
        }
    }

    // 输出最终牌序
    fprintf(file, "\n========== 最终牌序 ==========\n");
    for (int pos = 1; pos <= TOTAL_CHARACTERS; pos++) {
        int idx = findCharacterByPosition(pos);
        fprintf(file, "%d号牌: %s (原%d号)\n",
            pos,
            characters[idx].name,
            characters[idx].originalIndex);
    }

    // 输出统计信息
    fprintf(file, "\n========== 统计信息 ==========\n");

    // 每个角色的出牌次数
    int charCount[TOTAL_CHARACTERS] = { 0 };
    for (int i = 0; i < turnCount; i++) {
        for (int j = 0; j < TOTAL_CHARACTERS; j++) {
            if (characters[j].originalIndex == turnHistory[i]) {
                charCount[j]++;
                break;
            }
        }
    }

    fprintf(file, "各角色出牌次数：\n");
    for (int i = 0; i < TOTAL_CHARACTERS; i++) {
        fprintf(file, "%s (原%d号): %d 次 (%.1f%%)\n",
            characters[i].name,
            characters[i].originalIndex,
            charCount[i],
            turnCount > 0 ? (charCount[i] * 100.0 / turnCount) : 0);
    }

    fclose(file);
}

// 清空输入缓冲区
void clearInputBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}