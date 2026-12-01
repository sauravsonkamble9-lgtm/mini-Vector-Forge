#include <iostream>
#include <vector>
#include <unordered_map>
#include <stdexcept>
#include <fstream>
#include <string>
#include <queue>
#include <cmath>
#include <memory>
#include <sstream>
#include <limits>
#include <algorithm>
#include <utility>
#include <iomanip>
using namespace std;

class VectorStore {
    private:
      int dimension;
      unordered_map<int,vector<float>>mp;
    
    
    public:

        VectorStore(int dimension){
            if(dimension<=0){
                throw invalid_argument("dimension must be positive");
                return;
            }
            this->dimension=dimension;
        }

        int get_dimension(){
            return dimension;
        }

        void insert(int id,vector<float>values){
            if(values.size()!=dimension || values.size()==0){
                cout<<"dimension mismatched or vector is empty"<<endl;
                return;
            }
            mp[id]=values;
            
        }

        void update_vector(int id,vector<float>values){
            if(values.size()!=dimension){
                cout<<"dimension mismatched"<<endl;
                return;
            }
            if(mp.find(id)== mp.end()){
                cout<<"vector doesnt exist"<<endl;
                return;
            }
            mp[id]=values;
        }

        void delete_vector(int id){
            if(mp.find(id)== mp.end()){
                cout<<"vector with this id not found"<<endl;
                return;
            }
            mp.erase(id);
        }

        bool getVector(int id,vector<float>& results)const{
            if(mp.find(id)== mp.end()){
                cout<<"vector doesnt exist"<<endl;
                return false;
            }
            results=mp.at(id);
            return true;
        }

        const unordered_map<int,vector<float>> &get_all_vectors() const{
            return mp;
        }

};


class distanceMetric{
    public:
        virtual double calculate_distance(const vector<float>& a,
        const vector<float>& b)=0;
        virtual ~distanceMetric()=default;
};

class l2metric:public distanceMetric{
    public:
        double calculate_distance(const vector<float>&a,const vector<float>&b) override {
            if(a.size()!=b.size() || a.size()==0 ){
                throw invalid_argument("Invalid vectors");
            }
            double sum=0;
            for(int i=0;i<a.size();i++){
                sum+=(a[i]-b[i])*(a[i]-b[i]);
            }
            return sqrt(sum);
        }

};

class cosineMetric:public distanceMetric{
    public:
        double calculate_distance(const vector<float>&a,const vector<float>&b) override{
            //no need to validate sizez of vectors as we already check dimension while storing vectors

            if(a.size() != b.size() || a.empty()) {
                throw invalid_argument("Invalid vector dimensions");
            }
            double dot=0.0;
            for(int i=0;i<a.size();i++){
                dot+=(a[i]*b[i]);
            }
            double mod_a=0;
            double mod_b=0;
            for(int i=0;i<a.size();i++){
                mod_a+=(a[i])*(a[i]);
                mod_b+=(b[i])*(b[i]);
            }
            mod_a=sqrt(mod_a);
            mod_b=sqrt(mod_b);
            if(mod_a == 0 || mod_b ==0){
                throw invalid_argument("magnitude of vector is 0");
            }
            double cosine_distance=1.0 -(dot/(mod_a * mod_b));
            return cosine_distance;

        }

};


class dotMetric:public distanceMetric{
    public:
        double calculate_distance(const vector<float>&a,const vector<float>&b)override{
            if(a.size() != b.size() || a.empty()) {
                throw invalid_argument("Invalid vector dimensions");
            }
            double dot=0.0;
            for(int i=0;i<a.size();i++){
                dot+=(a[i]*b[i]);
            }
            dot=dot*(-1);
            return dot;

        }
};


class searchEngine{
    public:
        virtual vector<pair<double,int>> top_k(
            VectorStore& store,
            distanceMetric& metric,
            const vector<float>&query,
            int k,
            vector<pair<double,int>>* visited = nullptr
        )=0;
        virtual ~searchEngine()=default;
};

class bruteForceSearch:public searchEngine{
    public:
        vector<pair<double,int>> top_k(
            VectorStore& store,
            distanceMetric& metric,
            const vector<float>&query,
            int k,
            vector<pair<double,int>>* visited = nullptr
        )override{

            int dimensions=store.get_dimension();
            if(k<=0){
                return {};
            }
            if (query.size() != dimensions) {
                throw invalid_argument("dimension mismatch with query vector");
            }
            const auto& ump = store.get_all_vectors();
            priority_queue<pair<double,int>,vector<pair<double,int>>,greater<pair<double,int>>>pq;
            vector<pair<double,int>> top_k_distances;

            if(visited != nullptr){
                visited->clear();
            }

            for(const auto& [id,value]:ump){
                double d;
                try{
                    d=metric.calculate_distance(value,query);
                }
                catch(const invalid_argument&){
                    continue;
                }

                if(visited != nullptr){
                    visited->push_back({d,id});
                }

                pq.push({d,id});
            }

            while(!pq.empty() && top_k_distances.size()<k){

                top_k_distances.push_back(pq.top());
                pq.pop();
            }
            return top_k_distances;
        }
};


class vectorLog{
    private:
        ofstream file;
        int sequence=1;
        int dimension;
        string path;
    

    public:
        vectorLog(string p,int d):dimension(d),path(p){
            file.open(path,ios::app);
            if(!file.is_open()){
                throw runtime_error("File not opened");
            }

        }
        ~vectorLog(){
            file.close();
        }

        vectorLog(const vectorLog&) = delete;
        vectorLog& operator=(const vectorLog&) = delete;

        void log_insert(int id,vector<float>values){
            //dimension check remaining
            if (values.size() != dimension) {
                throw invalid_argument("Dimension mismatch");
            }
            if(file){
                file<<sequence<< "  INSERT  "<<id<<"  ";
                for(float x:values){
                    file<<x<<" ";
                }
                file<<'\n';
                file.flush();
                //endl flushes the buffer,but we used /n so had to put flush;
                if (!file) {
                    throw runtime_error("Failed to write INSERT log");
                }
                sequence++;
                
            }
            else{throw runtime_error("Log file is not writable");}
        }



        void log_delete(int id){
            if(file){
                file<<sequence<< "  DELETE  "<<id<<endl;
                //endl alredy flushes the buffer;
                
                file.flush();
            }    
            if (!file) {
                throw runtime_error("Failed to write DELETE log");
            }
            sequence++;
        }

        void recovery(VectorStore& store){
            ifstream input(path);
            if (!input.is_open()) {
                throw runtime_error("Could not open log file");
            }
            string op;
            int id,seq;
            int d=store.get_dimension();
            while (input >> seq >> op >> id) {
                if(op=="INSERT"){
                    vector<float>v(d);
                    for(int i=0;i<d;i++){
                        if (!(input >> v[i])) {
                            throw runtime_error("corrupted log entry");
                        }
                    }
                    store.insert(id,v);
                    
                }
                else if(op=="DELETE"){
                    
                    store.delete_vector(id);
                }
                else {
                    throw runtime_error("unknown operation in log");
                }
                sequence=seq+1;
            }
            if(!input.eof()){
                throw runtime_error("corrupted log entry (wrong dimension or damaged file)");
            }
            input.close();
            
        }

};




class vectorEngine{
    private:
        VectorStore store;
        distanceMetric &metric;
        vectorLog log;
        searchEngine &searcher;
        

    public:
        vectorEngine(int d,distanceMetric &m, searchEngine &s,string path="vectors.log"):store(d),metric(m),log(path,d),searcher(s){
            log.recovery(store);
            cout<<"recovery succesfull"<<endl;
        }

        void recover(){
            log.recovery(store);
        }

        void insert(int id,vector<float>values){
           if (values.empty() || values.size() != store.get_dimension()) {
                throw invalid_argument("Invalid vector");
            }
            log.log_insert(id,values);
            store.insert(id,values);
        }

        bool remove(int id){
            vector<float>temp;
            if(!store.getVector(id,temp)){
                cout<<"vector doesnt exist";
                return false;
            }
            log.log_delete(id);
            store.delete_vector(id);
            return true;
        }

        vector<pair<double,int>> search(int k,
            const vector<float>& query,vector<pair<double,int>>* visited = nullptr)
        {
            return searcher.top_k(store, metric, query, k, visited);
        }

};

unique_ptr<distanceMetric> create_metric(string name) {
    if (name == "l2") {
        return make_unique<l2metric>();
    }
    else if (name == "cosine") {
        return make_unique<cosineMetric>();
    }
    else if (name == "dot") {
        return make_unique<dotMetric>();
    }

    throw invalid_argument("Unknown metric");
}

#ifndef VECTORFORGE_TEST //this is for the tests.cpp code to ignore this main file, 
                         //so that the tests are given by the main file of tests.cpp,not by the CLI OF THIS FILE  
int main() {
    string metric_name;

    cout << "Enter metric (l2/cosine/dot): ";
    cin >> metric_name;
    auto metric = create_metric(metric_name);
    bruteForceSearch default_search;

    int dim;
    cout << "Enter dimension: ";
    if(!(cin >> dim) || dim<=0){
        cout << "dimension must be a positive number" << endl;
        return 1;
    }
    vectorEngine engine(dim, *metric, default_search);
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    while(true){
        cout<<">";
        cout<<"ENTER THE COMMAND  :  ";
        string line;
        getline(cin,line);
        stringstream ss(line);
        string operation;
        int id;
        
        ss >> operation ;
        //here id can be either vector id for insert operation or k for search function's top_k vector extraction
        try{
            if(operation=="INSERT"){
                if (!(ss >> id)) {
                    cout << "invalid INSERT command(correct:operation,id,vector)\n";
                    continue;
                }
                vector<float> values;
                float v;
                while (ss >> v) {
                    values.push_back(v);
                }
                engine.insert(id,values);
                cout<<"inserted sucessfully"<<endl;
            }

            else if(operation=="DELETE"){
                if(!(ss>>id)){
                    cout<<"invalid DELETE command(correct:operation,id)";
                    continue;
                }
                bool res=engine.remove(id);
                if(res==false){
                    cout<<"vector id not found"<<endl;
                    continue;
                }
                else if(res==true){cout<<"deleted vector with id "<<id<<endl;}
            }
            else if(operation=="SEARCH"){
                if(!(ss>>id)){
                    cout<<"invalid SEARCH command(correct:operation,k,query vector)";
                    continue;
                };
                vector<float> query;
                float v;
                while (ss >> v) {
                    query.push_back(v);
                }
                vector<pair<double,int>> visited;
                auto results=engine.search(id,query);
                for(auto [d,id]:results){
                    cout<<"ID :"<<id<<"---"<<"distance :"<<d<<endl;
                }
            }
            else if(operation=="RECOVER"){
                engine.recover();
                cout<<"recovery done"<<endl;
            }
            else if(operation=="QUIT"){
                cout<<"QUITTING CLI";
                break;
            }
            else{
                cout<<"command not found"<<endl;
            }
        }
        catch(const exception& e) {
            cout << "Error: " << e.what() << endl;
        }    
    }

    return 0;
}
#endif
