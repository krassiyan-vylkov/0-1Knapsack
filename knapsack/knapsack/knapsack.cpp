#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdlib>
#include <ctime>

const int POP_SIZE = 400;
const int ELITISM = 4;
const int TOURNAMENT_SIZE = 2;
//as in 1 in 5 of the children mutate
const int MUTATION_RATE = 5;

struct Item {
    int weight;
    int value;
};

std::vector<bool> generateBackPack(std::vector<Item>& itemsList, int numberOfItems) {
    std::vector<bool> backpack(numberOfItems);
    for (int i = 0; i < numberOfItems; i++) {
        backpack[i] = rand() % 2;
    }
    return backpack;
}

//we use the totall item value in the backpack as fitness (higher value = better)
int fitness(std::vector<bool>& backpack, std::vector<Item>& itemsList, int numberOfItems){
    int fit = 0;
    for (int i = 0; i < numberOfItems; i++) {
        if (backpack[i]) {
            fit = fit + itemsList[i].value;
        }
    }
    return fit;
}

int getWeight(std::vector<bool>& backpack, std::vector<Item>& itemsList, int numberOfItems) {
    int weight = 0;
    for (int i = 0; i < numberOfItems; i++) {
        if (backpack[i]) {
            weight = weight + itemsList[i].weight;
        }
    }
    return weight;
}

/*Since first thing we do is to sort the itemsList by their value/weight ratio,
itemIndexes is also sorted by that, so we just remove the items with worst ratio */
void adjustOverweightBackpack(std::vector<bool>& backpack, std::vector<Item>& itemsList, int numberOfItems, int backpackCapacity, int currWeight) {
    std::vector<int> itemIndexes;

    for (int i = 0; i < numberOfItems; i++) {
        if (backpack[i]) {
            itemIndexes.push_back(i);
        }
    }

    int currNumberOfItems = itemIndexes.size();

    while (currWeight > backpackCapacity) {
        int removedItemIndex = itemIndexes[currNumberOfItems - 1];
        backpack[removedItemIndex] = false;
        currWeight = currWeight - itemsList[removedItemIndex].weight;
        currNumberOfItems--;
    }
}

std::vector<std::vector<bool>> generateInitialPopulation(std::vector<Item>& itemsList, int numberOfItems, int backpackCapacity) {
    std::vector<std::vector<bool>> initialPopulation;
    int currentPopulation = 0;
    while (currentPopulation < POP_SIZE) {
        std::vector<bool> backpack = generateBackPack(itemsList,numberOfItems);
        int backpackWeight = getWeight(backpack, itemsList, numberOfItems);
        if (backpackWeight > backpackCapacity ) {
            adjustOverweightBackpack(backpack,itemsList,numberOfItems,backpackCapacity, backpackWeight);
        }
        initialPopulation.push_back(backpack);
        currentPopulation++;
    }

    return initialPopulation;
} 

std::vector<bool> tournamentSelection(std::vector<std::vector<bool>>& population, std::vector<Item>& itemsList, int numberOfItems) {
    std::vector<bool> winnerBackpack = population[rand() % POP_SIZE];
    for (int i = 1; i < TOURNAMENT_SIZE; i++) {
        std::vector<bool> contestantBackpack = population[rand() % POP_SIZE];

        if (fitness(winnerBackpack, itemsList, numberOfItems) < fitness(contestantBackpack, itemsList, numberOfItems)) {
            winnerBackpack = contestantBackpack;
        }
    }

    return winnerBackpack;
}

//we sort population by their fitness in descending order (highest totall value first, worst totall value last)
void insertionSortForPopulation(std::vector<std::vector<bool>>& population, std::vector<Item>& itemsList, int numberOfItems) {
    for (int i = 1; i < POP_SIZE; i++) {
        std::vector<bool> tempBackpack = population[i];
        int j = i - 1;
        while (j >= 0 && fitness(tempBackpack, itemsList, numberOfItems) > fitness(population[j], itemsList, numberOfItems)) {
            population[j + 1] = population[j];
            --j;
        }
        population[j + 1] = tempBackpack;
    }
}

double itemValueWeightRatio(Item& item) {
    return (double)item.value / item.weight;
}

//we sort the items by their value/weight ratio in descending order
void insertionSortForItems(std::vector<Item>& itemsList, int numberOfItems) {
    for (int i = 1; i < numberOfItems; i++) {
        Item tempItem = itemsList[i];
        int j = i - 1;
        while (j >= 0 && itemValueWeightRatio(tempItem) > itemValueWeightRatio(itemsList[j])) {
            itemsList[j + 1] = itemsList[j];
            --j;
        }
        itemsList[j + 1] = tempItem;
    }
}

void mutateBackpack(std::vector<bool>& backpack, int numberOfItems) {
        int mutateItemIndex = rand() % numberOfItems;
        backpack[mutateItemIndex] = !backpack[mutateItemIndex];
}

//we always have sorted by fitness populations as argument, so the elitism means to take the first few indexes
std::vector<std::vector<bool>> generateNewGeneration(std::vector<std::vector<bool>>& oldGeneration, std::vector<Item>& itemsList, int numberOfItems, int backpackCapacity) {
    std::vector<std::vector<bool>> newGeneration;

    for (int i = 0; i < ELITISM; i++) {
        newGeneration.push_back(oldGeneration[i]);
    }

    int currPopulation = ELITISM;

    //uniform crossover, we generate 1 kid per tournament winners pair
    while (currPopulation < POP_SIZE) {
        std::vector<bool> firstParent = tournamentSelection(oldGeneration,itemsList,numberOfItems);
        std::vector<bool> secondParent = tournamentSelection(oldGeneration, itemsList, numberOfItems);

        std::vector<bool> child;

        for (int i = 0; i < numberOfItems; i++) {
            int random = rand() % 2;
            if (random) {
                child.push_back(firstParent[i]);
            }
            else {
                child.push_back(secondParent[i]);
            }
        }

        int mutation = rand() % MUTATION_RATE;
        if (mutation == 0) {
            mutateBackpack(child,numberOfItems);
        }

        int childWeight = getWeight(child,itemsList, numberOfItems);

        if (childWeight > backpackCapacity) {
            adjustOverweightBackpack(child,itemsList,numberOfItems,backpackCapacity,childWeight);
        }

        newGeneration.push_back(child);
        currPopulation++;
    }
    insertionSortForPopulation(newGeneration,itemsList,numberOfItems);

    return newGeneration;
}

//function used for testing
void printPopulation(std::vector<std::vector<bool>>& population, std::vector<Item>& itemsList, int numberOfItems) {
    for (int i = 0; i < population.size(); i++) {
        for (int j = 0; j < population[i].size(); j++) {
            std::cout << population[i][j];
        }
        std::cout << " with fitness: " << fitness(population[i], itemsList, numberOfItems)  << " and weight: " << getWeight(population[i], itemsList, numberOfItems) << std::endl;
    }
}

int main()
{
    int backpackCapacity;
    int numberOfItems;

    //file input used for testing
    /*std::ifstream inputFile("input2.txt");
    inputFile >> backpackCapacity >> numberOfItems;*/

    std::cin >> backpackCapacity >> numberOfItems;
    std::vector<Item> itemsList(numberOfItems);
    std::srand(time(0));

    for (int i = 0; i < numberOfItems; i++) {
        Item item;
        //file input used for testing
        //inputFile >> item.weight >> item.value;
        std::cin >> item.weight >> item.value;
        itemsList[i] = item;
    }

    insertionSortForItems(itemsList, numberOfItems);

    std::vector<std::vector<bool>> population = generateInitialPopulation(itemsList,numberOfItems,backpackCapacity);
    insertionSortForPopulation(population, itemsList, numberOfItems);
    int bestValue = fitness(population[0], itemsList, numberOfItems);
    std::cout <<  bestValue << std::endl;

    //we have 18 generations in totall, we print the first, the second and every other even number generation
    for (int i = 1; i < 18; i++) {
        population = generateNewGeneration(population, itemsList, numberOfItems, backpackCapacity);
        if (i % 2) {
            bestValue = fitness(population[0], itemsList, numberOfItems);
            std::cout << bestValue << std::endl;
        }
    }

    std::cout << std::endl << bestValue << std::endl;

    return 0;
}