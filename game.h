#ifndef GAME_H
#define GAME_H

#include <string>

struct Node;
struct GameState;
class Card;
class Pile;

/**
 * Skill card type
 * MULTIPLIER: Increases the score multiplier for the next score card
 * HEAD_BUTT: Moves the card at the bottom (tail) of the discard pile to the top (head) of the draw pile
 */
enum SkillCardType {
    MULTIPLIER,
    HEAD_BUTT,
};

/** 
 * Card base class
 */
class Card {
public:
    explicit Card() = default;
    virtual ~Card() = default;
    virtual void play(GameState& game_state) = 0;
    virtual bool isPowerCard() const { return false; }
};

/** 
 * Score card class
 */
class ScoreCard: public Card {
private:
    int point_;
public:
    explicit ScoreCard(int point);
    void play(GameState &game_state) override;
    ~ScoreCard() override = default;
};

/** 
 * Skill card class
 */
class SkillCard: public Card {
private:
    SkillCardType type_;
public:
    explicit SkillCard(SkillCardType skill_card_type);
    void play(GameState &game_state) override;
    ~SkillCard() override = default;
};

/**
 * Power card class
 */
class PowerCard: public Card {
private:
    int plus_count_;
public:
    explicit PowerCard(int plus_count);
    void play(GameState &game_state) override;
    ~PowerCard() override = default;
    bool isPowerCard() const override { return true; }
};

/** 
 * Linked list node structure
 */
struct Node {
    Card* card;
    Node* next;
    Node(Card* c) : card(c), next(nullptr) {}
};

/** 
 * Pile class
 */
class Pile {
private:
    int size_;
    Node* head_;
    Node* tail_;

public:
    friend void outShuffle(GameState&);
    friend void inShuffle(GameState&);
    friend void oddEvenShuffle(GameState&);
    friend class GameController;

    Pile();
    ~Pile();

    int size() const {
        return size_;
    }

    bool empty() const {
        return size_ == 0;
    }

    void appendCard(Card* card);
    
    // Additional methods
    void appendNode(Node* node);
    void prependNode(Node* node);
    Node* popHead();
    Node* popTail();
    Node* removeNode(int index); // 1-based
    void clear();
};

/**
 * Game state structure
 */
struct GameState {
    Pile hand_{};            // Hand pile
    Pile draw_pile_{};       // Draw pile
    Pile discard_pile_{};    // Discard pile
    
    int score_ = 0;
    int power_bonus_ = 0;
    int multiplier_ = 1;
};

void outShuffle(GameState &game_state);
void inShuffle(GameState &game_state);
void oddEvenShuffle(GameState &game_state);

/**
 * Game controller class
 */
class GameController {
private:
    GameState game_state_;
    void (*shuffle_)(GameState&);
public:
    explicit GameController(int mode);

    void draw();
    void play(int card_to_play);
    void finish();
    void shuffle();
    int queryScore();

    int queryDrawPileSize() const {
        return game_state_.draw_pile_.size();
    }

    int queryHandSize() const {
        return game_state_.hand_.size();
    }

    int queryDiscardPileSize() const {
        return game_state_.discard_pile_.size();
    }

    Pile& drawPile() {
        return game_state_.draw_pile_;
    }
};

// ================= 洗牌函数实现 ===================

void outShuffle(GameState& game_state) {
    Pile& draw = game_state.draw_pile_;
    Pile& discard = game_state.discard_pile_;
    
    while (!discard.empty()) {
        draw.appendNode(discard.popHead());
    }
}

void inShuffle(GameState& game_state) {
    Pile& draw = game_state.draw_pile_;
    Pile& discard = game_state.discard_pile_;
    
    while (!discard.empty()) {
        draw.appendNode(discard.popTail());
    }
}

void oddEvenShuffle(GameState& game_state) {
    Pile& draw = game_state.draw_pile_;
    Pile& discard = game_state.discard_pile_;
    
    Pile oddPile;
    Pile evenPile;
    
    int index = 1;
    while (!discard.empty()) {
        Node* node = discard.popHead();
        if (index % 2 != 0) {
            oddPile.appendNode(node);
        } else {
            evenPile.appendNode(node);
        }
        index++;
    }
    
    while (!oddPile.empty()) {
        draw.appendNode(oddPile.popHead());
    }
    while (!evenPile.empty()) {
        draw.appendNode(evenPile.popHead());
    }
}

// ================= Card Class Implementation ===========================

ScoreCard::ScoreCard(int point) : point_(point) {}

void ScoreCard::play(GameState &game_state) {
    game_state.score_ += (point_ + game_state.power_bonus_) * game_state.multiplier_;
    game_state.multiplier_ = 1;
}

SkillCard::SkillCard(SkillCardType skill_card_type) : type_(skill_card_type) {}

void SkillCard::play(GameState &game_state) {
    if (type_ == MULTIPLIER) {
        game_state.multiplier_ += 1;
    } else if (type_ == HEAD_BUTT) {
        if (!game_state.discard_pile_.empty()) {
            Node* tailNode = game_state.discard_pile_.popTail();
            game_state.draw_pile_.prependNode(tailNode);
        }
    }
}

PowerCard::PowerCard(int plus_count) : plus_count_(plus_count) {}

void PowerCard::play(GameState &game_state) {
    game_state.power_bonus_ += plus_count_;
}

// ================= Pile Class Implementation ===========================

Pile::Pile() : size_(0), head_(nullptr), tail_(nullptr) {}

Pile::~Pile() {
    clear();
}

void Pile::clear() {
    while (head_ != nullptr) {
        Node* temp = head_;
        head_ = head_->next;
        delete temp->card;
        delete temp;
    }
    tail_ = nullptr;
    size_ = 0;
}

void Pile::appendCard(Card* card) {
    Node* newNode = new Node(card);
    appendNode(newNode);
}

void Pile::appendNode(Node* node) {
    if (!node) return;
    node->next = nullptr;
    if (tail_ == nullptr) {
        head_ = tail_ = node;
    } else {
        tail_->next = node;
        tail_ = node;
    }
    size_++;
}

void Pile::prependNode(Node* node) {
    if (!node) return;
    if (head_ == nullptr) {
        head_ = tail_ = node;
        node->next = nullptr;
    } else {
        node->next = head_;
        head_ = node;
    }
    size_++;
}

Node* Pile::popHead() {
    if (head_ == nullptr) return nullptr;
    Node* temp = head_;
    head_ = head_->next;
    if (head_ == nullptr) {
        tail_ = nullptr;
    }
    temp->next = nullptr;
    size_--;
    return temp;
}

Node* Pile::popTail() {
    if (head_ == nullptr) return nullptr;
    if (head_ == tail_) {
        Node* temp = head_;
        head_ = tail_ = nullptr;
        size_--;
        return temp;
    }
    Node* curr = head_;
    while (curr->next != tail_) {
        curr = curr->next;
    }
    Node* temp = tail_;
    tail_ = curr;
    tail_->next = nullptr;
    size_--;
    return temp;
}

Node* Pile::removeNode(int index) {
    if (index < 1 || index > size_) return nullptr;
    if (index == 1) return popHead();
    
    Node* curr = head_;
    for (int i = 1; i < index - 1; ++i) {
        curr = curr->next;
    }
    Node* temp = curr->next;
    curr->next = temp->next;
    if (temp == tail_) {
        tail_ = curr;
    }
    temp->next = nullptr;
    size_--;
    return temp;
}

// ================= Game Controller Class Implementation ======================

GameController::GameController(int mode) {
    if (mode == 1) {
        shuffle_ = outShuffle;
    } else if (mode == 2) {
        shuffle_ = inShuffle;
    } else if (mode == 3) {
        shuffle_ = oddEvenShuffle;
    } else {
        shuffle_ = nullptr;
    }
}

void GameController::draw() {
    for (int i = 0; i < 5; ++i) {
        if (game_state_.draw_pile_.empty()) {
            if (!game_state_.discard_pile_.empty()) {
                shuffle();
            } else {
                break;
            }
        }
        if (!game_state_.draw_pile_.empty()) {
            Node* node = game_state_.draw_pile_.popHead();
            game_state_.hand_.appendNode(node);
        }
    }
}

void GameController::play(int card_to_play) {
    Node* node = game_state_.hand_.removeNode(card_to_play);
    if (node) {
        node->card->play(game_state_);
        if (node->card->isPowerCard()) {
            delete node->card;
            delete node;
        } else {
            game_state_.discard_pile_.appendNode(node);
        }
    }
}

void GameController::shuffle() {
    if (shuffle_) {
        shuffle_(game_state_);
    }
}

void GameController::finish() {
    while (!game_state_.hand_.empty()) {
        Node* node = game_state_.hand_.popHead();
        game_state_.discard_pile_.appendNode(node);
    }
}

int GameController::queryScore() {
    return game_state_.score_;
}

#endif //GAME_H