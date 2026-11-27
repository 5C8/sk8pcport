// Host test (lane F): the merged state graphs read by Skate 1's own XML parser.
//
// Build (tools/data/graph_host.py does it): Skate1PC's packages/rwxml/1.01.00 source/rwparser.cpp and
// include/rw/core/xml/*.h are COPIED unchanged into a scratch folder and compiled with this file and two
// stub headers (eaassert/eaassert.h, rw/core/stdc/string.h). Skate1PC is never edited.
//
// The include / $param$ handling below is sk8/code/state/StateParser.cpp (ReadFile, Parser::Parse,
// StartElement / EndElement) copied with the graph objects (State, Transition, ...) replaced by a plain
// element tree, the file loader by fopen and the asserts by error exits. Output: one line per element,
// "depth<TAB>tag<TAB>k=v<TAB>k=v..." in document order; an <include> adds no node, the included file's
// top-level elements become children of the including state (StateParser parses them below mParentState).
// stderr: the rwxml Parse() result per file and whether EndDocument (the root graph's Process()) ran.
#include "rw/core/xml/parser.h"
#include "rw/core/stdc/string.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

struct Node {
    std::string tag;
    std::vector<std::pair<std::string, std::string>> attrs;
    std::vector<std::unique_ptr<Node>> kids;
};

static void Fail(const char *msg, const char *a) {
    fprintf(stderr, "ERROR: %s %s\n", msg, a ? a : "");
    exit(2);
}

enum { MAX_PARAM_LEN = 25, MAX_EXTRA_REPLACE_SIZE = 1024, kReadFilePadding = 256 };

typedef std::vector<std::pair<std::string, std::string>> Attrs;

// XMLAttributeMap is an eastl::map<string, string>: the last attribute of a name wins.
static const char *GetAttr(const Attrs &a, const char *name) {
    const char *v = NULL;
    for (const auto &kv : a)
        if (kv.first == name) v = kv.second.c_str();
    return v;
}

static char *ReadFile(const char *filename, const char *pre, const char *post, int &sizeOut) {
    FILE *f = fopen(filename, "rb");
    if (!f) Fail("StateGraph::Parser: Cant open file", filename);
    fseek(f, 0, SEEK_END);
    long file_size = ftell(f);
    fseek(f, 0, SEEK_SET);
    std::vector<char> file(file_size + 1);
    if (file_size && fread(file.data(), 1, file_size, f) != (size_t)file_size) Fail("read", filename);
    fclose(f);
    const unsigned preLength = (unsigned)strlen(pre), postLength = (unsigned)strlen(post);
    const int bufferSize = (int)(preLength + postLength + file_size + kReadFilePadding);
    char *buffer = new char[bufferSize];
    memset(buffer, 0, bufferSize);
    strcpy(buffer, pre);
    memcpy(buffer + strlen(buffer), file.data(), file_size);
    strcat(buffer, post);
    sizeOut = bufferSize;
    return buffer;
}

class HostParser : public rw::core::xml::ICallback {
public:
    Node *mParent;
    std::vector<Node *> mStack;
    std::string mRootPath;
    int mDocEnded = 0;
    HostParser(Node *parent, const std::string &root) : mParent(parent), mRootPath(root) {}

    void Parse(const std::string &filename, const Attrs *attributes) {
        std::string fn = filename;
        for (char &c : fn)
            if (c == '\\') c = '/';
        static const char pre[] = "<stategraph>\n";
        static const char post[] = "</stategraph>\n";
        int buffSize = 0;
        char *data = ReadFile(fn.c_str(), pre, post, buffSize);
        bool ok;
        if (attributes != NULL && attributes->size() > 1) {
            char param[MAX_PARAM_LEN];
            char *dataReplaced = new char[buffSize + MAX_EXTRA_REPLACE_SIZE];
            char *dataReplacedHead = dataReplaced;
            const char *tail = data;
            const char *replaceStart = strchr(tail, '$');
            while (replaceStart != NULL) {
                const int copyAmount = (int)(replaceStart - tail);
                memcpy(dataReplacedHead, tail, copyAmount);
                dataReplacedHead += copyAmount;
                const char *replaceEnd = strchr(replaceStart + 1, '$');
                if (!replaceEnd) Fail("Replace parameters should be surrounded by $", fn.c_str());
                const int replaceParamLength = (int)(replaceEnd - replaceStart - 1);
                if (!(replaceParamLength < MAX_PARAM_LEN)) Fail("replaceParamLength < MAX_PARAM_LEN", fn.c_str());
                memcpy(param, replaceStart + 1, replaceParamLength);
                param[replaceParamLength] = '\0';
                const char *replaceWith = GetAttr(*attributes, param);
                if (!replaceWith) Fail("attributes->HasAttribute(param)", param);
                const int replaceWithLength = (int)strlen(replaceWith);
                if (!((dataReplacedHead - dataReplaced) + replaceWithLength < buffSize + MAX_EXTRA_REPLACE_SIZE)) Fail("replace size", fn.c_str());
                memcpy(dataReplacedHead, replaceWith, replaceWithLength);
                dataReplacedHead += replaceWithLength;
                tail = replaceEnd + 1;
                replaceStart = strchr(tail, '$');
            }
            if (!((int)((dataReplacedHead - dataReplaced) + strlen(tail)) < buffSize + MAX_EXTRA_REPLACE_SIZE)) Fail("replace size", fn.c_str());
            strcpy(dataReplacedHead, tail);
            rw::core::xml::Parser parser(this);
            ok = parser.Parse(dataReplaced);
            delete[] dataReplaced;
        } else {
            rw::core::xml::Parser parser(this);
            ok = parser.Parse(data);
        }
        delete[] data;
        fprintf(stderr, "%s\t%s\t%s\n", ok ? "parsed" : "PARSE-FALSE", fn.c_str(), mDocEnded ? "end" : "no-EndDocument");
    }
    void StartDocument() override {}
    void EndDocument() override {
        mDocEnded = 1;
        if (!mStack.empty()) Fail("XCORE_ASSERT(mStack.empty())", "");
    }
    void StartElement(const char *name, unsigned namelen, const rw::core::xml::Attribute *a, unsigned n) override {
        std::string name2(name, name + namelen);
        if (name2 == "stategraph") return;
        Attrs attr;
        for (unsigned i = 0; i < n; ++i)
            attr.emplace_back(std::string(a[i].name, a[i].nameLen), std::string(a[i].value, a[i].valueLen));
        Node *parent = mStack.empty() ? mParent : mStack.back();
        if (name2 == "include") {
            const char *filename = GetAttr(attr, "filename");
            if (!filename) Fail("XCORE_ASSERT(attr.HasAttribute(\"filename\"))", "");
            if (!parent) Fail("XCORE_ASSERT(parentState)", filename);
            HostParser sub(parent, mRootPath);
            sub.Parse(mRootPath + filename, &attr);
            mStack.push_back(NULL);
            return;
        }
        if (name2 != "state" && name2 != "transition" && name2 != "expression" && name2 != "condition" &&
            name2 != "behaviour" && name2 != "hook") {
            if (name2 == "param") {
                // parent->AddParam(attr): recorded under the parent for the dump; no graph object is pushed
                if (parent) {
                    auto nd = std::make_unique<Node>();
                    nd->tag = name2;
                    nd->attrs = attr;
                    parent->kids.push_back(std::move(nd));
                }
            } else {
                fprintf(stderr, "State Unknown: %s\n", name2.c_str());
            }
            mStack.push_back(NULL);
            return;
        }
        if (!parent) Fail("element without parent", name2.c_str());
        auto nd = std::make_unique<Node>();
        nd->tag = name2;
        nd->attrs = attr;
        Node *raw = nd.get();
        parent->kids.push_back(std::move(nd));
        mStack.push_back(raw);
    }
    void EndElement(const char *name, unsigned namelen) override {
        std::string name2(name, name + namelen);
        if (name2 != "stategraph") mStack.pop_back();
    }
    void Cdata(const char *, unsigned) override {}
    void Characters(const char *, unsigned) override {}
    unsigned GetErrorCount() const override { return 0; }
};

static void Dump(FILE *o, const Node *n, int depth) {
    for (const auto &k : n->kids) {
        fprintf(o, "%d\t%s", depth, k->tag.c_str());
        for (const auto &kv : k->attrs) fprintf(o, "\t%s=%s", kv.first.c_str(), kv.second.c_str());
        fputc('\n', o);
        Dump(o, k.get(), depth + 1);
    }
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: stategraph_host <graph.xml> <dump.tsv>\n");
        return 1;
    }
    std::string fn = argv[1];
    for (char &c : fn)
        if (c == '\\') c = '/';
    std::string root = fn.substr(0, fn.find_last_of('/') + 1);   // no root path: the file's directory
    Node top;
    HostParser p(&top, root);
    p.Parse(fn, NULL);
    FILE *o = fopen(argv[2], "wb");
    Dump(o, &top, 0);
    fclose(o);
    return 0;
}
