#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <cstdint>

struct ListNode
{
    ListNode* prev = nullptr;
    ListNode* next = nullptr;
    ListNode* rand = nullptr;
    std::string data;

    ListNode(const std::string& nodeData) : data(nodeData){}
};

class ListGuard
{
private:
    std::vector<ListNode*> nodes;

public:
    void add(ListNode* node)
    {
        nodes.push_back(node);
    }

    ~ListGuard()
    {
        for (ListNode* node : nodes)
        {
            delete node;
        }
    }

    void release()
    {
        nodes.clear();
    }
};

class ListSerializer
{
public:
    static ListNode* build_from_text_file(const std::string& inputPath)
    {
        std::ifstream inputFile(inputPath);
        if (!inputFile.is_open())
        {
            return nullptr;
        }

        std::string currentLine;
        std::vector<ListNode*> createdNodes;
        std::vector<int64_t> randomIndices;
        ListGuard allocationGuard;

        while (std::getline(inputFile, currentLine))
        {
            if (currentLine.empty())
            {
                continue;
            }

            size_t separatorPosition = currentLine.find(';');
            if (separatorPosition == std::string::npos)
            {
                continue;
            }

            std::string content = currentLine.substr(0, separatorPosition);
            int64_t randomIndex = -1;

            try
            {
                randomIndex = std::stoll(currentLine.substr(separatorPosition + 1));
            }
            catch (...)
            {
                continue;
            }

            ListNode* newNode = new ListNode(content);
            allocationGuard.add(newNode);
            createdNodes.push_back(newNode);
            randomIndices.push_back(randomIndex);
        }

        if (createdNodes.empty())
        {
            return nullptr;
        }

        for (size_t i = 0; i < createdNodes.size(); ++i)
        {
            if (i > 0)
            {
                createdNodes[i]->prev = createdNodes[i - 1];
            }

            if (i < createdNodes.size() - 1)
            {
                createdNodes[i]->next = createdNodes[i + 1];
            }

            int64_t targetIndex = randomIndices[i];
            if (targetIndex >= 0 && targetIndex < static_cast<int64_t>(createdNodes.size()))
            {
                createdNodes[i]->rand = createdNodes[static_cast<size_t>(targetIndex)];
            }
        }

        allocationGuard.release();
        return createdNodes.front();
    }

    static void serialize_to_binary(ListNode* head, const std::string& outputPath)
    {
        std::ofstream outputFile(outputPath, std::ios::binary);
        if (!outputFile.is_open())
        {
            return;
        }

        std::unordered_map<ListNode*, int64_t> pointerToIndexMap;
        std::vector<ListNode*> sequentialNodes;

        ListNode* iterator = head;
        int64_t currentIndex = 0;
        while (iterator)
        {
            pointerToIndexMap[iterator] = currentIndex++;
            sequentialNodes.push_back(iterator);
            iterator = iterator->next;
        }

        int64_t totalNodesCount = static_cast<int64_t>(sequentialNodes.size());
        outputFile.write(reinterpret_cast<const char*>(&totalNodesCount), sizeof(totalNodesCount));

        for (ListNode* node : sequentialNodes)
        {
            int32_t stringLength = static_cast<int32_t>(node->data.size());
            outputFile.write(reinterpret_cast<const char*>(&stringLength), sizeof(stringLength));
            outputFile.write(node->data.c_str(), stringLength);

            int64_t randomIndex = -1;
            if (node->rand)
            {
                randomIndex = pointerToIndexMap[node->rand];
            }
            outputFile.write(reinterpret_cast<const char*>(&randomIndex), sizeof(randomIndex));
        }
    }

    static ListNode* deserialize_from_binary(const std::string& inputPath)
    {
        std::ifstream inputFile(inputPath, std::ios::binary);
        if (!inputFile.is_open())
        {
            return nullptr;
        }

        int64_t nodesCount = 0;
        if (!inputFile.read(reinterpret_cast<char*>(&nodesCount), sizeof(nodesCount)))
        {
            return nullptr;
        }

        if (nodesCount < 0 || nodesCount > 1000000)
        {
            return nullptr;
        }

        std::vector<ListNode*> reconstructedNodes;
        std::vector<int64_t> storedRandomIndices;
        reconstructedNodes.reserve(static_cast<size_t>(nodesCount));
        ListGuard allocationGuard;

        for (int64_t i = 0; i < nodesCount; ++i)
        {
            int32_t dataLength = 0;
            if (!inputFile.read(reinterpret_cast<char*>(&dataLength), sizeof(dataLength)))
            {
                return nullptr;
            }

            if (dataLength < 0 || dataLength > 1000)
            {
                return nullptr;
            }

            std::string buffer(static_cast<size_t>(dataLength), ' ');
            if (!inputFile.read(&buffer[0], dataLength))
            {
                return nullptr;
            }

            ListNode* newNode = new ListNode(buffer);
            allocationGuard.add(newNode);
            reconstructedNodes.push_back(newNode);

            int64_t randomIndex = -1;
            if (!inputFile.read(reinterpret_cast<char*>(&randomIndex), sizeof(randomIndex)))
            {
                return nullptr;
            }
            storedRandomIndices.push_back(randomIndex);
        }

        for (int64_t i = 0; i < nodesCount; ++i)
        {
            size_t idx = static_cast<size_t>(i);
            if (i > 0)
            {
                reconstructedNodes[idx]->prev = reconstructedNodes[idx - 1];
            }

            if (i < nodesCount - 1)
            {
                reconstructedNodes[idx]->next = reconstructedNodes[idx + 1];
            }

            int64_t targetIndex = storedRandomIndices[idx];
            if (targetIndex >= 0 && targetIndex < nodesCount)
            {
                reconstructedNodes[idx]->rand = reconstructedNodes[static_cast<size_t>(targetIndex)];
            }
        }

        allocationGuard.release();
        return reconstructedNodes.empty() ? nullptr : reconstructedNodes.front();
    }

    static void clear_list_memory(ListNode* head)
    {
        while (head)
        {
            ListNode* nodeToDelete = head;
            head = head->next;
            delete nodeToDelete;
        }
    }
};

int main()
{
    ListNode* initialList = ListSerializer::build_from_text_file("inlet.in");

    if (initialList)
    {
        ListSerializer::serialize_to_binary(initialList, "outlet.out");

        ListNode* restoredList = ListSerializer::deserialize_from_binary("outlet.out");

        ListSerializer::clear_list_memory(initialList);
        ListSerializer::clear_list_memory(restoredList);
    }
    return 0;
}
